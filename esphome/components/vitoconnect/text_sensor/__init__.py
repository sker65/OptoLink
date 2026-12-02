import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import CONF_ADDRESS, CONF_FORMAT, CONF_LENGTH

from .. import CONF_VITOCONNECT_ID, VitoConnect, vitoconnect_ns

DEPENDENCIES = ["vitoconnect"]

OPTOLINKTextSensor = vitoconnect_ns.class_(
    "OPTOLINKTextSensor", text_sensor.TextSensor
)
TextFormat = vitoconnect_ns.enum("TextFormat", is_class=True)

FORMATS = {
    # raw bytes as hex string, e.g. "20C2"
    "hex": TextFormat.FORMAT_HEX,
    # 9-byte error history entry: "<message> (0xNN) – dd.mm.yyyy HH:MM:SS"
    "error_entry": TextFormat.FORMAT_ERROR_ENTRY,
    # 9-byte error history entry in the old OptoLink firmware payload format:
    # "dd.mm.yy HH:MM:SS Uhr#<message>#NN"
    "error_entry_legacy": TextFormat.FORMAT_ERROR_ENTRY_LEGACY,
}


def _validate(config):
    if config[CONF_FORMAT] != "hex" and config[CONF_LENGTH] != 9:
        raise cv.Invalid("error_entry formats require length: 9")
    return config


CONFIG_SCHEMA = cv.All(
    text_sensor.text_sensor_schema(OPTOLINKTextSensor).extend(
        {
            cv.GenerateID(CONF_VITOCONNECT_ID): cv.use_id(VitoConnect),
            cv.Required(CONF_ADDRESS): cv.uint16_t,
            cv.Required(CONF_LENGTH): cv.int_range(min=1, max=9),
            cv.Optional(CONF_FORMAT, default="hex"): cv.enum(FORMATS, lower=True),
        }
    ),
    _validate,
)


async def to_code(config):
    var = await text_sensor.new_text_sensor(config)
    hub = await cg.get_variable(config[CONF_VITOCONNECT_ID])
    cg.add(var.setAddress(config[CONF_ADDRESS]))
    cg.add(var.setLength(config[CONF_LENGTH]))
    cg.add(var.set_format(config[CONF_FORMAT]))
    cg.add(hub.register_datapoint(var))
