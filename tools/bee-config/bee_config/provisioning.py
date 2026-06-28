from __future__ import annotations

from typing import TypeAlias

from pydantic import AliasChoices, BaseModel, ConfigDict, Field, PositiveInt

ProvisioningValue: TypeAlias = float | int | str


class IngressProvisioning(BaseModel):
    """Ingress settings accepted in the nested provisioning file shape."""

    model_config = ConfigDict(extra="forbid", populate_by_name=True)

    url: str | None = None
    scale_token: str | None = Field(
        default=None,
        validation_alias=AliasChoices("scaleToken", "scale_token"),
    )


class WifiProvisioning(BaseModel):
    """WiFi settings accepted in the nested provisioning file shape."""

    model_config = ConfigDict(extra="forbid")

    ssid: str | None = None
    password: str | None = None


class CellularProvisioning(BaseModel):
    """Cellular settings accepted in the nested provisioning file shape."""

    model_config = ConfigDict(extra="forbid", populate_by_name=True)

    apn: str | None = None
    username: str | None = None
    password: str | None = None
    sim_pin: str | None = Field(
        default=None,
        validation_alias=AliasChoices("simPin", "sim_pin"),
    )


class Hx711Provisioning(BaseModel):
    """HX711 calibration settings accepted in the nested provisioning file shape."""

    model_config = ConfigDict(extra="forbid", populate_by_name=True)

    scale_factor: float | None = Field(
        default=None,
        validation_alias=AliasChoices("scaleFactor", "scale_factor"),
    )
    tare_offset: float | None = Field(
        default=None,
        validation_alias=AliasChoices("tareOffset", "tare_offset"),
    )


class SleepProvisioning(BaseModel):
    """Sleep interval settings accepted in the nested provisioning file shape."""

    model_config = ConfigDict(extra="forbid")

    seconds: PositiveInt | None = None


class ProvisioningConfig(BaseModel):
    """Runtime configuration file accepted by the host provisioning CLI."""

    model_config = ConfigDict(extra="forbid", populate_by_name=True)

    ingress: IngressProvisioning | None = None
    wifi: WifiProvisioning | None = None
    cellular: CellularProvisioning | None = None
    hx711: Hx711Provisioning | None = None
    sleep: SleepProvisioning | None = None

    ingress_url: str | None = Field(
        default=None,
        validation_alias=AliasChoices("ingress.url"),
    )
    scale_token: str | None = Field(
        default=None,
        validation_alias=AliasChoices("scale.token", "ingress.scaleToken"),
    )
    wifi_ssid: str | None = Field(
        default=None,
        validation_alias=AliasChoices("wifi.ssid"),
    )
    wifi_password: str | None = Field(
        default=None,
        validation_alias=AliasChoices("wifi.password"),
    )
    cellular_apn: str | None = Field(
        default=None,
        validation_alias=AliasChoices("cellular.apn"),
    )
    cellular_username: str | None = Field(
        default=None,
        validation_alias=AliasChoices("cellular.username"),
    )
    cellular_password: str | None = Field(
        default=None,
        validation_alias=AliasChoices("cellular.password"),
    )
    cellular_sim_pin: str | None = Field(
        default=None,
        validation_alias=AliasChoices("cellular.simPin", "cellular.sim_pin"),
    )
    hx711_scale_factor: float | None = Field(
        default=None,
        validation_alias=AliasChoices("hx711.scaleFactor", "hx711.scale_factor"),
    )
    hx711_tare_offset: float | None = Field(
        default=None,
        validation_alias=AliasChoices("hx711.tareOffset", "hx711.tare_offset"),
    )
    sleep_seconds: PositiveInt | None = Field(
        default=None,
        validation_alias=AliasChoices("sleep.seconds"),
    )

    def to_cli_values(self) -> dict[str, ProvisioningValue]:
        """Return firmware CLI keys after merging nested and flat file shapes."""
        values: dict[str, ProvisioningValue] = {}

        if self.ingress is not None:
            _set_if_present(values, "ingress.url", self.ingress.url)
            _set_if_present(values, "scale.token", self.ingress.scale_token)
        if self.wifi is not None:
            _set_if_present(values, "wifi.ssid", self.wifi.ssid)
            _set_if_present(values, "wifi.password", self.wifi.password)
        if self.cellular is not None:
            _set_if_present(values, "cellular.apn", self.cellular.apn)
            _set_if_present(values, "cellular.username", self.cellular.username)
            _set_if_present(values, "cellular.password", self.cellular.password)
            _set_if_present(values, "cellular.sim_pin", self.cellular.sim_pin)
        if self.hx711 is not None:
            _set_if_present(values, "hx711.scale_factor", self.hx711.scale_factor)
            _set_if_present(values, "hx711.tare_offset", self.hx711.tare_offset)
        if self.sleep is not None:
            _set_if_present(values, "sleep.seconds", self.sleep.seconds)

        _set_if_present(values, "ingress.url", self.ingress_url)
        _set_if_present(values, "scale.token", self.scale_token)
        _set_if_present(values, "wifi.ssid", self.wifi_ssid)
        _set_if_present(values, "wifi.password", self.wifi_password)
        _set_if_present(values, "cellular.apn", self.cellular_apn)
        _set_if_present(values, "cellular.username", self.cellular_username)
        _set_if_present(values, "cellular.password", self.cellular_password)
        _set_if_present(values, "cellular.sim_pin", self.cellular_sim_pin)
        _set_if_present(values, "hx711.scale_factor", self.hx711_scale_factor)
        _set_if_present(values, "hx711.tare_offset", self.hx711_tare_offset)
        _set_if_present(values, "sleep.seconds", self.sleep_seconds)

        return values


def _set_if_present(
    values: dict[str, ProvisioningValue],
    key: str,
    value: ProvisioningValue | None,
) -> None:
    if value is not None:
        values[key] = value
