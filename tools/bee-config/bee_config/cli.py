from __future__ import annotations

import time
from pathlib import Path
from typing import Annotated

import click
import serial
import typer
from pydantic import ValidationError

from bee_config.port_detection import PortDetectionError, choose_serial_port
from bee_config.provisioning import ProvisioningConfig

app = typer.Typer(
    name="bee-config",
    help="Configure Bee Thing firmware over the serial config CLI.",
    no_args_is_help=True,
    pretty_exceptions_show_locals=False,
)

PortOption = Annotated[
    str | None,
    typer.Option("--port", "-p", help="Serial port connected to the device."),
]
BaudOption = Annotated[int, typer.Option("--baud", "-b", help="Serial baudrate.")]
TimeoutOption = Annotated[float, typer.Option("--timeout", help="Read timeout in seconds.")]


class FirmwareSerialSession:
    """Small line-oriented client for the firmware's serial config shell."""

    def __init__(self, port: str, baudrate: int, timeout: float) -> None:
        self._timeout = timeout
        self._serial = serial.Serial(port=port, baudrate=baudrate, timeout=0.1)

    def close(self) -> None:
        """Close the underlying serial device."""
        self._serial.close()

    def wait_ready(self) -> str:
        """Block until the firmware prints its prompt."""
        return self._read_until_prompt(probe=True)

    def command(self, line: str, expect_prompt: bool = True) -> str:
        """Send one command and return text printed before the next prompt.

        Commands such as ``run`` and ``reboot`` intentionally leave config mode,
        so they do not print another prompt. For those commands, callers set
        ``expect_prompt`` to false and read until the serial line goes idle.
        """
        self._serial.write((line + "\n").encode("utf-8"))
        self._serial.flush()
        if expect_prompt:
            return self._read_until_prompt()
        return self._read_until_idle()

    def _read_until_prompt(self, probe: bool = False) -> str:
        """Read output until the interactive ``bee>`` prompt is observed."""
        prompt = b"bee> "
        deadline = time.monotonic() + self._timeout
        next_probe = time.monotonic()
        buffer = bytearray()
        while time.monotonic() < deadline:
            if probe and time.monotonic() >= next_probe:
                self._serial.write(b"\n")
                self._serial.flush()
                next_probe = time.monotonic() + 0.5
            chunk = self._serial.read(max(1, self._serial.in_waiting))
            if chunk:
                buffer.extend(chunk)
                prompt_index = buffer.find(prompt)
                if prompt_index >= 0:
                    return buffer[:prompt_index].decode("utf-8", errors="replace").strip()
        raise FirmwarePromptTimeoutError("Timed out waiting for firmware config prompt.")

    def _read_until_idle(self) -> str:
        """Read output for commands that intentionally do not return to prompt."""
        deadline = time.monotonic() + self._timeout
        buffer = bytearray()
        while time.monotonic() < deadline:
            chunk = self._serial.read(max(1, self._serial.in_waiting))
            if chunk:
                buffer.extend(chunk)
                deadline = time.monotonic() + 0.3
        return buffer.decode("utf-8", errors="replace").strip()


def _resolve_port(port: str | None) -> str:
    """Use the requested port or auto-detect one likely Bee Thing device."""
    if port:
        return port
    try:
        return choose_serial_port()
    except PortDetectionError as error:
        raise click.ClickException(str(error)) from error


def _with_session(port: str | None, baud: int, timeout: float) -> FirmwareSerialSession:
    """Open a session and wait until the device is ready for commands."""
    resolved_port = _resolve_port(port)
    try:
        session = FirmwareSerialSession(resolved_port, baud, timeout)
    except serial.SerialException as error:
        message = f"Could not open serial port {resolved_port}: {error}"
        raise click.ClickException(message) from error

    try:
        session.wait_ready()
    except FirmwarePromptTimeoutError:
        session.close()
        raise
    return session


def _send(
    port: str | None, baud: int, timeout: float, command: str, expect_prompt: bool = True
) -> None:
    """Send one firmware command and echo its response for simple subcommands."""
    try:
        session = _with_session(port, baud, timeout)
    except (FirmwarePromptTimeoutError, serial.SerialException) as error:
        raise click.ClickException(str(error)) from error
    try:
        response = session.command(command, expect_prompt=expect_prompt)
        if response:
            typer.echo(response)
    except (FirmwarePromptTimeoutError, serial.SerialException) as error:
        raise click.ClickException(str(error)) from error
    finally:
        session.close()


class FirmwarePromptTimeoutError(TimeoutError):
    """Raised when a serial device does not expose the firmware prompt in time."""


@app.command()
def show(
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Show the current runtime configuration."""
    _send(port, baud, timeout, "show")


@app.command()
def get(
    key: Annotated[str, typer.Argument(help="Configuration key.")],
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Read one configuration value."""
    _send(port, baud, timeout, f"get {key}")


@app.command("set")
def set_config(
    key: Annotated[str, typer.Argument(help="Configuration key.")],
    value: Annotated[str, typer.Argument(help="Configuration value.")],
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Set one configuration value in memory."""
    _send(port, baud, timeout, f'set {key} "{value}"')


@app.command()
def validate(
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Validate the in-memory runtime configuration."""
    _send(port, baud, timeout, "validate")


@app.command()
def save(
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Persist the current runtime configuration."""
    _send(port, baud, timeout, "save")


@app.command("factory-reset")
def factory_reset(
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Clear persisted runtime configuration."""
    _send(port, baud, timeout, "factory-reset")


@app.command()
def reboot(
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Ask the firmware to reboot."""
    _send(port, baud, timeout, "reboot", expect_prompt=False)


@app.command()
def run(
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Leave config mode and run one measurement cycle."""
    _send(port, baud, timeout, "run", expect_prompt=False)


@app.command()
def provision(
    config_file: Annotated[Path, typer.Argument(help="JSON provisioning file.")],
    port: PortOption = None,
    baud: BaudOption = 115200,
    timeout: TimeoutOption = 5.0,
) -> None:
    """Apply a JSON config file, validate it, and save it."""
    try:
        config = ProvisioningConfig.model_validate_json(config_file.read_text(encoding="utf-8"))
    except ValidationError as error:
        raise typer.BadParameter(str(error)) from error

    # Apply all values first, then validate and save as one provisioning flow.
    commands = [f'set {key} "{value}"' for key, value in config.to_cli_values().items()]
    commands.extend(["validate", "save"])

    try:
        session = _with_session(port, baud, timeout)
    except FirmwarePromptTimeoutError as error:
        raise click.ClickException(str(error)) from error
    try:
        # Stop immediately if the firmware rejects any command.
        for command in commands:
            try:
                response = session.command(command)
            except (FirmwarePromptTimeoutError, serial.SerialException) as error:
                raise click.ClickException(str(error)) from error
            if response:
                typer.echo(response)
            if response.startswith("ERR"):
                raise typer.Exit(code=1)
    finally:
        session.close()


if __name__ == "__main__":
    app()
