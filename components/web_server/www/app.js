const DEVICE_IDS = {
    TELEVISION: 0,
    RECEIVER: 1,
    SET_TOP_BOX: 2
};

const COMMANDS_BY_DEVICE = {
    [DEVICE_IDS.TELEVISION]: [
        { label: "Power On", command: "power_on", style: "primary" },
        { label: "Power Off", command: "power_off", style: "power" },
        { label: "Volume −", command: "volume_down" },
        { label: "Volume +", command: "volume_up" },
        { label: "Mute", command: "mute" },
        { label: "Channel −", command: "channel_down" },
        { label: "Channel +", command: "channel_up" }
    ],

    [DEVICE_IDS.RECEIVER]: [
        { label: "Power On", command: "power_on", style: "primary" },
        { label: "Power Off", command: "power_off", style: "power" },
        { label: "Volume −", command: "volume_down" },
        { label: "Volume +", command: "volume_up" },
        { label: "Mute", command: "mute" }
    ],

    [DEVICE_IDS.SET_TOP_BOX]: [
        { label: "Power On", command: "power_on", style: "primary" },
        { label: "Power Off", command: "power_off", style: "power" },
        { label: "Channel −", command: "channel_down" },
        { label: "Channel +", command: "channel_up" },
        { label: "↑", command: "navigate_up" },
        { label: "↓", command: "navigate_down" },
        { label: "←", command: "navigate_left" },
        { label: "→", command: "navigate_right" },
        { label: "Select", command: "select", style: "primary" },
        { label: "Back", command: "back" }
    ]
};

const devicesContainer = document.getElementById("devices");
const statusElement = document.getElementById("status");

let isBusy = false;

function setStatus(message, type = "") {
    statusElement.textContent = message;
    statusElement.className = "status";

    if (type) {
        statusElement.classList.add(type);
    }
}

function setBusy(busy) {
    isBusy = busy;

    document.querySelectorAll("button").forEach((button) => {
        button.disabled = busy;
    });
}

async function sendCommand(deviceId, command) {
    const response = await fetch("/api/commands", {
        method: "POST",
        headers: {
            "Content-Type": "application/json"
        },
        body: JSON.stringify({
            deviceId: deviceId,
            command: command
        })
    });

    let responseBody = {};

    try {
        responseBody = await response.json();
    } catch {
        // The server did not return JSON.
    }

    if (!response.ok) {
        throw new Error(
            responseBody.error ||
            `Server returned HTTP ${response.status}`
        );
    }

    if (response.status !== 202 || responseBody.accepted !== true) {
        throw new Error("The server did not confirm command acceptance.");
    }

    return responseBody;
}

async function runCommand(deviceId, command, deviceName) {
    if (isBusy) {
        return;
    }

    setBusy(true);
    setStatus(`Sending ${command} to ${deviceName}...`);

    try {
        const response = await sendCommand(deviceId, command);
        const status = response.status || "accepted";

        setStatus(
            `${command} ${status} for ${deviceName}. ` +
            "Device receipt and execution are not confirmed.",
            "success"
        );
    } catch (error) {
        console.error("Command failed:", error);
        setStatus(`Could not send command: ${error.message}`, "error");
    } finally {
        setBusy(false);
    }
}

function createCommandButton(device, commandInfo) {
    const button = document.createElement("button");

    button.type = "button";
    button.className = "control-button";

    if (commandInfo.style) {
        button.classList.add(commandInfo.style);
    }

    button.textContent = commandInfo.label;

    button.addEventListener("click", () => {
        runCommand(
            device.id,
            commandInfo.command,
            device.name
        );
    });

    return button;
}

function renderDevice(device) {
    const card = document.createElement("article");
    card.className = "device-card";

    const header = document.createElement("div");
    header.className = "device-header";

    const name = document.createElement("div");
    name.className = "device-name";
    name.textContent = device.name || `Device ${device.id}`;

    const type = document.createElement("div");
    type.className = "device-type";
    type.textContent = device.type || "";

    header.append(name, type);

    const controls = document.createElement("div");
    controls.className = "device-controls";

    const commands = COMMANDS_BY_DEVICE[device.id] || [];

    commands.forEach((commandInfo) => {
        controls.appendChild(
            createCommandButton(device, commandInfo)
        );
    });

    card.append(header, controls);

    return card;
}

async function loadDevices() {
    if (isBusy) {
        return;
    }

    devicesContainer.replaceChildren();

    const loading = document.createElement("p");
    loading.className = "loading";
    loading.textContent = "Loading devices...";
    devicesContainer.appendChild(loading);

    try {
        const response = await fetch("/api/devices");

        if (!response.ok) {
            throw new Error(`Server returned HTTP ${response.status}`);
        }

        const devices = await response.json();

        if (!Array.isArray(devices)) {
            throw new Error("Unexpected device response.");
        }

        devicesContainer.replaceChildren();

        if (devices.length === 0) {
            const empty = document.createElement("p");
            empty.className = "empty-state";
            empty.textContent = "No devices found.";
            devicesContainer.appendChild(empty);
            return;
        }

        devices.forEach((device) => {
            devicesContainer.appendChild(renderDevice(device));
        });

        setStatus("Devices loaded.", "success");
    } catch (error) {
        console.error("Failed to load devices:", error);

        devicesContainer.replaceChildren();

        const message = document.createElement("p");
        message.className = "empty-state";
        message.textContent = `Unable to load devices: ${error.message}`;

        devicesContainer.appendChild(message);

        setStatus("Could not load devices.", "error");
    }
}

async function runActivity(commands, activityName) {
    if (isBusy) {
        return;
    }

    setBusy(true);
    setStatus(`Starting ${activityName}...`);

    let acceptedCount = 0;
    let transmittedCount = 0;

    try {
        for (const item of commands) {
            const responseBody = await sendCommand(item.deviceId, item.command);
            acceptedCount++;

            if (responseBody.status === "transmitted") {
                transmittedCount++;
            }
        }

        setStatus(
            `${activityName}: ${transmittedCount} of ${acceptedCount} ` +
            "command(s) transmitted. Device receipt and execution are not confirmed.",
            transmittedCount === acceptedCount ? "success" : "error"
        );
    } catch (error) {
        console.error("Activity failed:", error);

        setStatus(
            `${activityName} was interrupted. ` +
            `${acceptedCount} command(s) were accepted before the error: ` +
            error.message,
            "error"
        );
    } finally {
        setBusy(false);
    }
}

function initializeActivities() {
    document.getElementById("watch-tv").addEventListener("click", () => {
        runActivity([
            { deviceId: DEVICE_IDS.TELEVISION, command: "power_on" },
            { deviceId: DEVICE_IDS.RECEIVER, command: "power_on" },
            { deviceId: DEVICE_IDS.SET_TOP_BOX, command: "power_on" }
        ], "Watch TV");
    });

    document.getElementById("listen-music").addEventListener("click", () => {
        runActivity([
            { deviceId: DEVICE_IDS.RECEIVER, command: "power_on" }
        ], "Listen to Music");
    });

    document.getElementById("power-off").addEventListener("click", () => {
        runActivity([
            { deviceId: DEVICE_IDS.TELEVISION, command: "power_off" },
            { deviceId: DEVICE_IDS.RECEIVER, command: "power_off" },
            { deviceId: DEVICE_IDS.SET_TOP_BOX, command: "power_off" }
        ], "Power Off");
    });

    document.getElementById("refresh-devices").addEventListener(
        "click",
        loadDevices
    );
}

document.addEventListener("DOMContentLoaded", () => {
    initializeActivities();
    loadDevices();
});