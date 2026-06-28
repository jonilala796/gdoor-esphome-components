import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    CONF_ID,
    STATE_CLASS_TOTAL_INCREASING,
    ENTITY_CATEGORY_DIAGNOSTIC,
)
from .. import DOMAIN, GdoorComponent, gdoor_esphome_ns

CODEOWNERS = ["@dtill"]
DEPENDENCIES = [DOMAIN]

GDoorDiagSensor = gdoor_esphome_ns.class_(
    "GDoorDiagSensor", sensor.Sensor, cg.Component
)

CONF_RX_COUNT = "rx_count"
CONF_RX_VALID_COUNT = "rx_valid_count"
CONF_RX_ERROR_COUNT = "rx_error_count"

DIAG_SENSOR_SCHEMA = sensor.sensor_schema(
    accuracy_decimals=0,
    state_class=STATE_CLASS_TOTAL_INCREASING,
    entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.Required("gdoor_id"): cv.use_id(GdoorComponent),
        cv.Optional(CONF_RX_COUNT): DIAG_SENSOR_SCHEMA.extend(
            {cv.GenerateID(): cv.declare_id(GDoorDiagSensor)}
        ),
        cv.Optional(CONF_RX_VALID_COUNT): DIAG_SENSOR_SCHEMA.extend(
            {cv.GenerateID(): cv.declare_id(GDoorDiagSensor)}
        ),
        cv.Optional(CONF_RX_ERROR_COUNT): DIAG_SENSOR_SCHEMA.extend(
            {cv.GenerateID(): cv.declare_id(GDoorDiagSensor)}
        ),
    }
)


async def _setup_diag_sensor(config, key, parent, sensor_type):
    if key not in config:
        return
    conf = config[key]
    var = cg.new_Pvariable(conf[CONF_ID])
    await cg.register_component(var, conf)
    await sensor.register_sensor(var, conf)
    cg.add(var.set_parent(parent))
    cg.add(var.set_sensor_type(sensor_type))


async def to_code(config):
    parent = await cg.get_variable(config["gdoor_id"])
    await _setup_diag_sensor(config, CONF_RX_COUNT, parent, 0)
    await _setup_diag_sensor(config, CONF_RX_VALID_COUNT, parent, 1)
    await _setup_diag_sensor(config, CONF_RX_ERROR_COUNT, parent, 2)
