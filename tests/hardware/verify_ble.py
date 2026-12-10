"""Use only with your isolated test board and a non-actuating bench load."""
import argparse
import asyncio
import json
import math

from bleak import BleakClient, BleakScanner

SERVICE = "12345678-1234-5678-1234-56789abcdef0"
WIFI = "abcdef01-1234-5678-1234-56789abcdef0"
SENSOR = "abcdef02-1234-5678-1234-56789abcdef0"
CONTROL = "abcdef03-1234-5678-1234-56789abcdef0"


async def verify(address: str, expect_control: bool) -> None:
    for attempt in range(2):
        device = await BleakScanner.find_device_by_address(address, timeout=20)
        if device is None:
            raise RuntimeError(f"Board did not advertise on connection attempt {attempt + 1}")
        async with BleakClient(device, timeout=20) as client:
            service = client.services.get_service(SERVICE)
            if service is None:
                raise RuntimeError("Provisioning service is missing")
            if (service.get_characteristic(CONTROL) is not None) != expect_control:
                raise RuntimeError("Motor characteristic visibility differs from firmware configuration")
            if service.get_characteristic(SENSOR) is None:
                raise RuntimeError("Sensor characteristic is missing")
            credential = service.get_characteristic(WIFI)
            if credential is None or "write" not in credential.properties:
                raise RuntimeError("Bench credential write characteristic is missing")
            messages = asyncio.Queue()
            await client.start_notify(SENSOR, lambda _, data: messages.put_nowait(bytes(data)))
            payload = json.loads(await asyncio.wait_for(messages.get(), timeout=15))
            sensors = payload.get("sensors")
            if not isinstance(sensors, dict):
                raise RuntimeError("Unexpected sensor payload")
            for key, lower, upper in (("temperature", -40, 80), ("humidity", 0, 100)):
                value = sensors.get(key)
                if (type(value) not in (int, float) or not math.isfinite(value)
                        or not lower <= value <= upper or value == -1):
                    raise RuntimeError(f"Invalid DHT22 {key}; check the sensor wiring")
            if payload.get("motor_status") != "OFF":
                raise RuntimeError("Default or post-disconnect indicator state is not OFF")
            await client.stop_notify(SENSOR)
    print("PASS service discovery, configured motor visibility, notifications, BLE reconnect")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("address", help="BLE address or host-specific device ID of your test board")
    parser.add_argument("--expect-control", action="store_true")
    args = parser.parse_args()
    asyncio.run(verify(args.address, args.expect_control))
