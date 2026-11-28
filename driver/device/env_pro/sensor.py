import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import i2c, sensor
from esphome.const import (
    CONF_HUMIDITY,
    CONF_ID,
    CONF_PRESSURE,
    CONF_TEMPERATURE,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_PRESSURE,
    DEVICE_CLASS_TEMPERATURE,
    STATE_CLASS_MEASUREMENT,
    UNIT_CELSIUS,
    UNIT_HECTOPASCAL,
    UNIT_PARTS_PER_MILLION,
    UNIT_PERCENT,
)

DEPENDENCIES = ["i2c"]

EnvPro = cg.esphome_ns.namespace("env_pro").class_("EnvPro", cg.Component, i2c.I2CDevice)

CHANNELS = (
    (CONF_TEMPERATURE, UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE, 1),
    (CONF_HUMIDITY, UNIT_PERCENT, DEVICE_CLASS_HUMIDITY, 1),
    (CONF_PRESSURE, UNIT_HECTOPASCAL, DEVICE_CLASS_PRESSURE, 1),
    ("iaq", "", None, 0),
    ("co2_equivalent", UNIT_PARTS_PER_MILLION, None, 0),
    ("breath_voc_equivalent", UNIT_PARTS_PER_MILLION, None, 2),
    ("iaq_accuracy", "", None, 0),
)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(EnvPro),
            **{
                cv.Required(channel): sensor.sensor_schema(
                    unit_of_measurement=unit,
                    **({"device_class": device_class} if device_class else {}),
                    state_class=STATE_CLASS_MEASUREMENT,
                    accuracy_decimals=decimals,
                )
                for channel, unit, device_class, decimals in CHANNELS
            },
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(i2c.i2c_device_schema(0x77))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)
    cg.add_library(
        "BME68x Sensor library",
        None,
        "https://github.com/boschsensortec/Bosch-BME68x-Library.git#4f37df69dde205e4f58d2bb9a45568c61e128e86",
    )
    cg.add_library(
        "bsec2",
        None,
        "https://github.com/boschsensortec/Bosch-BSEC2-Library.git#0dac6ea22739ed9d91442da5283f36133b86b771",
    )
    channels = [await sensor.new_sensor(config[channel]) for channel, _, _, _ in CHANNELS]
    cg.add(var.set_channels(*channels))
