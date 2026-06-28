from __future__ import annotations

from dataclasses import dataclass

from serial.tools import list_ports
from serial.tools.list_ports_common import ListPortInfo

ESPRESSIF_USB_JTAG_VID_PID = (0x303A, 0x1001)
KNOWN_USB_BRIDGES = {
    (0x10C4, 0xEA60),  # Silicon Labs CP210x
    (0x1A86, 0x7523),  # QinHeng CH340
    (0x0403, 0x6001),  # FTDI FT232
}


@dataclass(frozen=True)
class SerialPortCandidate:
    """Stable snapshot of pyserial's OS-specific port metadata."""

    device: str
    description: str
    hwid: str
    vid: int | None
    pid: int | None
    manufacturer: str | None
    product: str | None


class PortDetectionError(ValueError):
    """Raised when automatic port selection cannot make a safe choice."""


def list_serial_ports() -> list[SerialPortCandidate]:
    """Return serial ports sorted by OS device name for deterministic scoring."""
    ports = sorted(list_ports.comports())
    return [_from_list_port_info(port) for port in ports]


def choose_serial_port(candidates: list[SerialPortCandidate] | None = None) -> str:
    """Choose the most likely Bee Thing serial port or explain why it cannot."""
    available = list_serial_ports() if candidates is None else candidates
    scored = sorted(
        ((score_serial_port(port), port) for port in available),
        key=lambda item: (-item[0], item[1].device),
    )
    plausible = [(score, port) for score, port in scored if score > 0]

    if not plausible:
        raise PortDetectionError("No likely Bee Thing serial port found. Pass --port explicitly.")

    best_score = plausible[0][0]
    best_ports = [port for score, port in plausible if score == best_score]
    if len(best_ports) > 1:
        details = ", ".join(_describe_port(port) for port in best_ports)
        raise PortDetectionError(
            f"Multiple likely serial ports found: {details}. Pass --port explicitly."
        )

    return best_ports[0].device


def score_serial_port(port: SerialPortCandidate) -> int:
    """Score ports using stable USB metadata before falling back to strong hints."""
    score = 0
    vid_pid = (port.vid, port.pid)
    device = port.device.lower()
    search_text = " ".join(
        value
        for value in [port.description, port.hwid, port.manufacturer or "", port.product or ""]
        if value
    ).lower()

    if vid_pid == ESPRESSIF_USB_JTAG_VID_PID:
        score += 100
    elif vid_pid in KNOWN_USB_BRIDGES:
        score += 60

    if "usbmodem" in device:
        score += 70
    if "usbserial" in device:
        score += 50

    if "bee thing" in search_text:
        score += 100
    if "espressif" in search_text:
        score += 40
    if "usb jtag" in search_text or ("usb" in search_text and "serial" in search_text):
        score += 30
    if "cp210" in search_text or "ch340" in search_text or "ftdi" in search_text:
        score += 20
    if "bluetooth" in search_text or "debug-console" in device:
        score -= 100

    return score


def _from_list_port_info(port: ListPortInfo) -> SerialPortCandidate:
    return SerialPortCandidate(
        device=port.device,
        description=port.description,
        hwid=port.hwid,
        vid=port.vid,
        pid=port.pid,
        manufacturer=port.manufacturer,
        product=port.product,
    )


def _describe_port(port: SerialPortCandidate) -> str:
    if port.description:
        return f"{port.device} ({port.description})"
    return port.device
