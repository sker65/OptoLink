// Host tests for the vitoconnect P300 protocol layer against a simulated Vitotronic.
// No hardware, no ESPHome. Run: esphome/tests/run.sh

#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>

#include "vitoconnect_codec.h"
#include "vitoconnect_optolinkP300.h"

uint32_t g_fake_millis = 1;

using namespace esphome::vitoconnect;
using Bytes = std::vector<uint8_t>;

// ------------------------------------------------------------------ test helpers
static int g_failures = 0;
static int g_checks = 0;
#define CHECK(cond)                                                          \
  do {                                                                       \
    ++g_checks;                                                              \
    if (!(cond)) {                                                           \
      ++g_failures;                                                          \
      printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);               \
    }                                                                        \
  } while (0)

static std::string hex(const Bytes &b) {
  std::string s;
  char buf[4];
  for (size_t i = 0; i < b.size(); i++) {
    snprintf(buf, sizeof(buf), i ? " %02X" : "%02X", b[i]);
    s += buf;
  }
  return s;
}

static uint8_t checksum(const Bytes &f) {  // sum of bytes 1..n-2
  uint8_t s = 0;
  for (size_t i = 1; i + 1 < f.size(); i++) s += f[i];
  return s;
}

// ------------------------------------------------------------------ simulated Vitotronic (P300)
class FakeVitotronic : public esphome::uart::UARTDevice {
 public:
  std::map<uint16_t, Bytes> memory;  // address -> bytes
  std::vector<Bytes> frames;         // complete 0x41 frames received from the ESP
  std::vector<std::string> protocol_errors;
  std::deque<uint8_t> to_esp;

  // fault injection
  bool answer_with_error_frame = false;
  bool stay_silent = false;
  Bytes extra_before_next_answer;

  int available() override { return (int) to_esp.size(); }
  int read() override {
    if (to_esp.empty()) return -1;
    uint8_t b = to_esp.front();
    to_esp.pop_front();
    return b;
  }
  void inject(const Bytes &b) { to_esp.insert(to_esp.end(), b.begin(), b.end()); }

  void write_array(const uint8_t *data, size_t len) override {
    Bytes in(data, data + len);
    if (in == Bytes{0x04}) {  // reset -> enquiry
      if (!stay_silent) inject({0x05});
      return;
    }
    if (in == Bytes{0x16, 0x00, 0x00}) {  // P300 init -> ACK
      if (!stay_silent) inject({0x06});
      return;
    }
    if (in == Bytes{0x06}) return;  // ESP acknowledges our answer
    if (in.empty() || in[0] != 0x41) {
      protocol_errors.push_back("unexpected bytes " + hex(in));
      return;
    }
    frames.push_back(in);
    handle_frame(in);
  }

 private:
  void handle_frame(const Bytes &f) {
    if (f.size() < 8 || f[1] != f.size() - 3) {
      protocol_errors.push_back("bad length " + hex(f));
      return;
    }
    if (f.back() != checksum(f)) {
      protocol_errors.push_back("bad checksum " + hex(f));
      return;
    }
    if (stay_silent) return;
    uint16_t addr = f[4] << 8 | f[5];
    uint8_t n = f[6];
    inject({0x06});  // frame accepted
    if (!extra_before_next_answer.empty()) {
      inject(extra_before_next_answer);
      extra_before_next_answer.clear();
    }
    Bytes ans;
    if (answer_with_error_frame) {
      ans = {0x41, 0x05, 0x03, f[3], f[4], f[5], n, 0};
    } else if (f[3] == 0x01) {  // read
      Bytes v = memory.count(addr) ? memory[addr] : Bytes(n, 0);
      v.resize(n, 0);
      ans = {0x41, (uint8_t) (5 + n), 0x01, 0x01, f[4], f[5], n};
      ans.insert(ans.end(), v.begin(), v.end());
      ans.push_back(0);
    } else if (f[3] == 0x02) {  // write
      if (f.size() != 8u + n) {
        protocol_errors.push_back("write length mismatch " + hex(f));
        return;
      }
      memory[addr] = Bytes(f.begin() + 7, f.begin() + 7 + n);
      ans = {0x41, 0x05, 0x01, 0x02, f[4], f[5], n, 0};
    } else {
      protocol_errors.push_back("unknown function " + hex(f));
      return;
    }
    ans.back() = checksum(ans);
    inject(ans);
  }
};

// ------------------------------------------------------------------ fixture
struct Result {
  int tag;
  Bytes data;
  bool error;
  uint8_t error_code;
};
static std::vector<Result> g_results;

static void on_data(uint8_t *data, uint8_t len, void *arg) {
  g_results.push_back({(int) (intptr_t) arg, Bytes(data, data + len), false, 0});
}
static void on_error(uint8_t err, void *arg) { g_results.push_back({(int) (intptr_t) arg, {}, true, err}); }

struct Fixture {
  FakeVitotronic vito;
  OptolinkP300 link{&vito};
  Fixture() {
    g_results.clear();
    link.onData(&on_data);
    link.onError(&on_error);
    link.begin();
    run(50);  // reset + init handshake
  }
  void run(int ms) {
    for (int i = 0; i < ms; i++) {
      link.loop();
      g_fake_millis++;
    }
  }
  void write(int tag, uint16_t addr, Bytes v) { CHECK(link.write(addr, v.size(), v.data(), (void *) (intptr_t) tag)); }
  void read(int tag, uint16_t addr, uint8_t n) { CHECK(link.read(addr, n, (void *) (intptr_t) tag)); }
};

// ------------------------------------------------------------------ tests
static void test_write_frame_reduced_room_temp() {
  // exactly the write that went wrong on the real boiler: 0x2307 = 15 °C
  Fixture f;
  f.vito.memory[0x2307] = {19};
  f.write(1, 0x2307, {15});
  f.run(200);
  CHECK(f.vito.frames.size() == 1);
  CHECK(f.vito.frames[0] == (Bytes{0x41, 0x06, 0x00, 0x02, 0x23, 0x07, 0x01, 0x0F, 0x42}));
  CHECK(f.vito.memory[0x2307] == Bytes{15});
  CHECK(g_results.size() == 1 && !g_results[0].error && g_results[0].data == Bytes{15});
  CHECK(f.vito.protocol_errors.empty());
}

static void test_many_queued_writes_keep_their_values() {
  // HA stepper sends 22, 21, ..., 15 in quick succession -> all queued before the first is sent.
  // Regression: queue copied a heap pointer that was freed -> random bytes were written.
  Fixture f;
  for (int v = 22; v >= 15; v--) f.write(v, 0x2307, {(uint8_t) v});
  f.run(2000);
  CHECK(f.vito.frames.size() == 8);
  for (size_t i = 0; i < f.vito.frames.size(); i++) {
    CHECK(f.vito.frames[i][7] == 22 - i);
  }
  CHECK(f.vito.memory[0x2307] == Bytes{15});
  CHECK(g_results.size() == 8);
  for (auto &r : g_results) CHECK(!r.error && r.data == Bytes{(uint8_t) r.tag});
  CHECK(f.vito.protocol_errors.empty());
}

static void test_write_then_read_back() {
  Fixture f;
  f.write(1, 0x2307, {15});
  f.read(2, 0x2307, 1);
  f.run(500);
  CHECK(g_results.size() == 2);
  CHECK(g_results[1].tag == 2 && g_results[1].data == Bytes{15});
}

static void test_reads_get_their_own_values() {
  Fixture f;
  f.vito.memory[0x0800] = {0x4B, 0x00};  // 7.5 °C
  f.vito.memory[0x0802] = {0xA3, 0x02};  // 67.5 °C
  f.vito.memory[0x7507] = {0x00, 0x20, 0x22, 0x10, 0x26, 0x03, 0x08, 0x59, 0x44};
  f.read(1, 0x0800, 2);
  f.read(2, 0x0802, 2);
  f.read(3, 0x7507, 9);
  f.run(1000);
  CHECK(g_results.size() == 3);
  CHECK(g_results[0].data == (Bytes{0x4B, 0x00}));
  CHECK(g_results[1].data == (Bytes{0xA3, 0x02}));
  CHECK(g_results[2].data == f.vito.memory[0x7507]);
}

static void test_stray_bytes_do_not_shift_values() {
  Fixture f;
  f.vito.memory[0x0800] = {0x4B, 0x00};
  f.vito.inject({0x05, 0x05, 0x17});  // garbage while idle
  f.run(20);
  f.vito.extra_before_next_answer = {0x05};  // garbage between ACK and answer
  f.read(1, 0x0800, 2);
  f.run(500);
  CHECK(g_results.size() == 1 && !g_results[0].error && g_results[0].data == (Bytes{0x4B, 0x00}));
}

static void test_error_frame_is_reported_and_queue_continues() {
  Fixture f;
  f.vito.memory[0x2306] = {24};
  f.vito.answer_with_error_frame = true;
  f.write(1, 0x2307, {15});
  f.run(300);
  f.vito.answer_with_error_frame = false;
  f.read(2, 0x2306, 1);
  f.run(300);
  CHECK(g_results.size() == 2);
  CHECK(g_results[0].tag == 1 && g_results[0].error);
  CHECK(g_results[1].tag == 2 && !g_results[1].error && g_results[1].data == Bytes{24});
}

static void test_silent_boiler_times_out_and_recovers() {
  Fixture f;
  f.vito.memory[0x2306] = {24};
  f.vito.stay_silent = true;
  f.read(1, 0x2306, 1);
  f.run(3000);
  CHECK(g_results.size() == 1 && g_results[0].error);
  f.vito.stay_silent = false;
  f.read(2, 0x2306, 1);
  f.run(3000);
  CHECK(g_results.size() == 2 && !g_results[1].error && g_results[1].data == Bytes{24});
}

static void test_number_encoding() {
  uint8_t b[2] = {0xEE, 0xEE};
  CHECK(encode_number(15.0f, 1.0f, 1, b) && b[0] == 0x0F);
  CHECK(encode_number(8.0f, 1.0f, 1, b) && b[0] == 0x08);
  CHECK(encode_number(55.0f, 1.0f, 1, b) && b[0] == 55);
  CHECK(encode_number(-3.5f, 0.1f, 2, b) && b[0] == 0xDD && b[1] == 0xFF);  // -35
  CHECK(!encode_number(300.0f, 1.0f, 1, b));
  CHECK(!encode_number(-1.0f, 1.0f, 1, b));
  uint8_t t[2] = {0x4B, 0x00};
  CHECK(decode_number(t, 2, 0.1f) > 7.49f && decode_number(t, 2, 0.1f) < 7.51f);
}

int main() {
  struct {
    const char *name;
    void (*fn)();
  } tests[] = {
      {"write frame 0x2307=15", test_write_frame_reduced_room_temp},
      {"many queued writes keep their values", test_many_queued_writes_keep_their_values},
      {"write then read back", test_write_then_read_back},
      {"reads get their own values", test_reads_get_their_own_values},
      {"stray bytes do not shift values", test_stray_bytes_do_not_shift_values},
      {"error frame reported, queue continues", test_error_frame_is_reported_and_queue_continues},
      {"silent boiler times out and recovers", test_silent_boiler_times_out_and_recovers},
      {"number encoding", test_number_encoding},
  };
  for (auto &t : tests) {
    int before = g_failures;
    t.fn();
    printf("%s %s\n", g_failures == before ? "ok  " : "FAIL", t.name);
  }
  printf("\n%d checks, %d failures\n", g_checks, g_failures);
  return g_failures ? 1 : 0;
}
