"""Use only with your isolated test board and a non-actuating bench load."""
import argparse
import asyncio
import json

from bleak import BleakClient, BleakScanner

SERVICE = "12345678-1234-5678-1234-56789abcdef0"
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
            messages = asyncio.Queue()
            await client.start_notify(SENSOR, lambda _, data: messages.put_nowait(bytes(data)))
            payload = json.loads(await asyncio.wait_for(messages.get(), timeout=15))
            if not isinstance(payload.get("sensors"), dict):
                raise RuntimeError("Unexpected sensor payload")
            await client.stop_notify(SENSOR)
    print("PASS service discovery, configured motor visibility, notifications, BLE reconnect")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("address", help="BLE address or host-specific device ID of your test board")
    parser.add_argument("--expect-control", action="store_true")
    args = parser.parse_args()
    asyncio.run(verify(args.address, args.expect_control))
