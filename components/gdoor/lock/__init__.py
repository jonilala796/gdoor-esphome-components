import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import lock
from esphome.const import CONF_ID
from .. import DOMAIN, GdoorComponent, gdoor_esphome_ns
from ..output import validate_payload_with_crc

CODEOWNERS = ["@dtill"]
DEPENDENCIES = [DOMAIN]

GDoorLock = gdoor_esphome_ns.class_("GDoorLock", lock.Lock, cg.Component)

CONF_OPEN_PAYLOAD = "open_payload"
CONF_AUTO_LOCK_TIMEOUT = "auto_lock_timeout"

CONFIG_SCHEMA = lock.lock_schema(GDoorLock).extend(
    {
        cv.Required("gdoor_id"): cv.use_id(GdoorComponent),
        cv.Required(CONF_OPEN_PAYLOAD): cv.All(
            cv.string,
            validate_payload_with_crc,
        ),
        cv.Optional(
            CONF_AUTO_LOCK_TIMEOUT, default="3s"
        ): cv.positive_time_period_milliseconds,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    parent = await cg.get_variable(config["gdoor_id"])
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await lock.register_lock(var, config)
    cg.add(var.set_parent(parent))
    cg.add(var.set_open_payload(config[CONF_OPEN_PAYLOAD]))
    cg.add(var.set_auto_lock_timeout(config[CONF_AUTO_LOCK_TIMEOUT]))
