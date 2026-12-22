import re
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import CONF_NAME
from .. import DOMAIN, GdoorComponent, gdoor_esphome_ns, GDOOR_BUSDATA_VALIDATOR

CODEOWNERS = ["@dtill"]
DEPENDENCIES = [DOMAIN]

CONF_FILTER_ACTION = "action"
CONF_FILTER_SOURCE = "source"
CONF_FILTER_DESTINATION = "destination"
CONF_FILTER_TYPE = "type"

_HEX_ADDR_RE = re.compile(r'^[0-9A-Fa-f]{6}$')


def validate_hex_address(value):
    value = cv.string_strict(value).strip().upper()
    if not _HEX_ADDR_RE.match(value):
        raise cv.Invalid(f"Address must be exactly 6 hex characters, got '{value}'")
    return value


def validate_binary_sensor_config(cfg):
    busdata = cfg.get("busdata", [])
    has_structured = any(
        cfg.get(k) for k in [CONF_FILTER_ACTION, CONF_FILTER_SOURCE,
                              CONF_FILTER_DESTINATION, CONF_FILTER_TYPE]
    )
    if not busdata and not has_structured:
        raise cv.Invalid(
            "Provide 'busdata' with at least one entry, or use structured "
            "filters (action, source, destination, type)"
        )
    if busdata and has_structured:
        raise cv.Invalid(
            "'busdata' cannot be combined with action/source/destination/type filters"
        )
    return cfg


GDoorActionSensor = gdoor_esphome_ns.class_(
    "GDoorActionSensor", binary_sensor.BinarySensor, cg.Component
)

CONFIG_SCHEMA = cv.All(
    binary_sensor.binary_sensor_schema(GDoorActionSensor).extend({
        cv.Required(CONF_NAME): cv.string,
        cv.Required("gdoor_id"): cv.use_id(GdoorComponent),
        cv.Optional("busdata", default=[]): cv.ensure_list(GDOOR_BUSDATA_VALIDATOR),
        cv.Optional(CONF_FILTER_ACTION): cv.string_strict,
        cv.Optional(CONF_FILTER_SOURCE): validate_hex_address,
        cv.Optional(CONF_FILTER_DESTINATION): validate_hex_address,
        cv.Optional(CONF_FILTER_TYPE): cv.string_strict,
    }).extend(cv.COMPONENT_SCHEMA),
    validate_binary_sensor_config,
)


async def to_code(config):
    parent = await cg.get_variable(config["gdoor_id"])
    var = cg.new_Pvariable(config[cv.GenerateID()])
    await cg.register_component(var, config)
    await binary_sensor.register_binary_sensor(var, config)
    cg.add(var.set_parent(parent))
    for busdata in config["busdata"]:
        cg.add(var.add_busdata(busdata))
    if CONF_FILTER_ACTION in config:
        cg.add(var.set_filter_action(config[CONF_FILTER_ACTION]))
    if CONF_FILTER_SOURCE in config:
        cg.add(var.set_filter_source(config[CONF_FILTER_SOURCE]))
    if CONF_FILTER_DESTINATION in config:
        cg.add(var.set_filter_destination(config[CONF_FILTER_DESTINATION]))
    if CONF_FILTER_TYPE in config:
        cg.add(var.set_filter_type(config[CONF_FILTER_TYPE]))
