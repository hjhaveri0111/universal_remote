Universal Remote - command layer patch

This patch adds:
- components/command_manager/
- POST /api/commands in the existing web_server component.

Apply the files from this patch at the root of your existing ESP-IDF project,
allowing the web_server files to be replaced.

Request format:
    POST /api/commands
    Content-Type: application/json

    {"deviceId":1,"command":"volume_up"}

Device IDs currently follow DeviceId's enum order:
    0 = Television
    1 = Receiver
    2 = SetTopBox

Supported command strings:
    power_on, power_off, volume_up, volume_down, mute,
    channel_up, channel_down, navigate_up, navigate_down,
    navigate_left, navigate_right, select, back

The initial compatibility matrix is a conservative placeholder:
- Television: power, volume, mute, channel
- Receiver: power, volume, mute
- Set-top box: power, channel, navigation, select, back

The command manager currently validates and logs accepted commands. It does
NOT transmit IR, Bluetooth, Wi-Fi, or ESP-NOW commands yet. A successful API
response is HTTP 202 with:
    {"accepted":true,"transport":"not_implemented"}

Test with curl (replace the IP address):
    curl -i -X POST http://192.168.68.X/api/commands \
      -H 'Content-Type: application/json' \
      -d '{"deviceId":1,"command":"volume_up"}'

Try an unsupported command:
    curl -i -X POST http://192.168.68.X/api/commands \
      -H 'Content-Type: application/json' \
      -d '{"deviceId":1,"command":"navigate_up"}'

After copying, rebuild and flash:
    idf.py build
    idf.py -p /dev/cu.usbserial-0001 flash monitor

Security note:
The original uploaded archive contained Wi-Fi credential header files. This
patch intentionally excludes them. Do not commit or redistribute those files.
Consider rotating the Wi-Fi password if the archive was shared beyond this
private development workflow.
