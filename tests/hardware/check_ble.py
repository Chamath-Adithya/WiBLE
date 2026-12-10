"""Check one owner-selected WiBLE bench board with disposable credentials."""
import argparse
import asyncio
import getpass
import json

from bleak import BleakClient, BleakScanner

CREDENTIAL = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
STATUS = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"


async def check(address, mode, payload):
    device = await BleakScanner.find_device_by_address(address, timeout=20)
    if device is None:
        raise RuntimeError("Expected bench device was not found")
    async with BleakClient(device, timeout=20) as client:
        statuses = asyncio.Queue()
        await client.start_notify(STATUS, lambda _, data: statuses.put_nowait(bytes(data)))
        start = asyncio.get_running_loop().time()
        await client.write_gatt_char(CREDENTIAL, payload, response=True)
        result = json.loads(await asyncio.wait_for(statuses.get(), timeout=30))
        elapsed = round(1000 * (asyncio.get_running_loop().time() - start))
        expected = {
            "accept": {"status": "SUCCESS", "msg": "WiFi connected"},
            "reject": {"status": "ERROR", "msg": "Authenticated BLE provisioning unavailable"},
            "invalid": {"status": "ERROR", "msg": "Invalid format"},
        }
        if result != expected[mode]:
            raise RuntimeError("Status did not match the selected check")
        print(json.dumps({"check": mode, "result": "pass", "notification_latency_ms": elapsed}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("address")
    parser.add_argument("mode", choices=("accept", "reject", "invalid"))
    args = parser.parse_args()
    payload = b'{}'
    if args.mode == "accept":
        ssid = input("Disposable AP SSID: ")
        password = getpass.getpass("Disposable AP password (empty for open): ")
        if any(char in ssid + password for char in '"\\') or not (1 <= len(ssid.encode()) <= 32):
            parser.error("Use a simple disposable SSID and password without quotes or backslashes")
        payload = json.dumps({"ssid": ssid, "pass": password}, separators=(",", ":"), ensure_ascii=False).encode()
    elif args.mode == "reject":
        payload = b'{"ssid":"bench","pass":""}'
    asyncio.run(check(args.address, args.mode, payload))
