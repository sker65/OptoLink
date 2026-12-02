import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import select
from esphome.const import CONF_ADDRESS, CONF_OPTIONS

from .. import CONF_VITOCONNECT_ID, VitoConnect, vitoconnect_ns

DEPENDENCIES = ["vitoconnect"]

OPTOLINKSelect = vitoconnect_ns.class_("OPTOLINKSelect", select.Select)


def _validate_options(value):
    # {raw byte value: label}
    value = cv.Schema({cv.uint8_t: cv.string_strict})(value)
    if not value:
        raise cv.Invalid("At least one option is required")
    labels = list(value.values())
    if len(set(labels)) != len(labels):
        raise cv.Invalid("Option labels must be unique")
    return value


CONFIG_SCHEMA = select.select_schema(OPTOLINKSelect).extend(
    {
        cv.GenerateID(CONF_VITOCONNECT_ID): cv.use_id(VitoConnect),
        cv.Required(CONF_ADDRESS): cv.uint16_t,
        cv.Required(CONF_OPTIONS): _validate_options,
    }
)


async def to_code(config):
    options = config[CONF_OPTIONS]
    var = await select.new_select(config, options=list(options.values()))
    hub = await cg.get_variable(config[CONF_VITOCONNECT_ID])
    cg.add(var.setAddress(config[CONF_ADDRESS]))
    cg.add(var.setLength(1))
    for raw in options:
        cg.add(var.add_raw_value(raw))
    cg.add(var.set_parent(hub))
    cg.add(hub.register_datapoint(var))
