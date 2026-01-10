# Bluetooth CLI Using BlueZ and sdbus-c++

## Introduction

This project implements a **C++ CLI Bluetooth application** that interacts with the Linux Bluetooth stack (**BlueZ**) using **D-Bus**.
The application can:

* Detect the Bluetooth adapter
* Scan nearby devices
* Display discovered devices
* Pair and connect to a selected device

Communication with BlueZ is handled using the **sdbus-c++** library.

---

## Initial Learning: Bluetooth Protocols

I started by understanding **Bluetooth fundamentals**, specifically **ATT (Attribute Protocol)** and **GATT (Generic Attribute Profile)**.
This helped me understand how Bluetooth devices expose services, characteristics, and how discovery and connections work at a protocol level.

I referred to the following resource during this phase:
[https://youtu.be/u4HY3OIk2-c?si=Sd0XwFZuhiVw5nIj](https://youtu.be/u4HY3OIk2-c?si=Sd0XwFZuhiVw5nIj)

---

## BlueZ and D-Bus Research

After understanding Bluetooth basics, I studied the official BlueZ D-Bus documentation:

* Adapter API
* Device API

From this, I learned that:

* Every Bluetooth entity is a D-Bus object
* Adapters implement `org.bluez.Adapter1`
* Devices implement `org.bluez.Device1`
* Properties are accessed via `org.freedesktop.DBus.Properties`

---

## Understanding the Object Model

To simplify the BlueZ object hierarchy, I used **ChatGPT to generate a JSON-like representation** of adapters and devices.
This helped visualize object paths, interfaces, and properties, making the D-Bus structure easier to reason about.

```bash
{
  "/org/bluez/hci0": {
    "org.bluez.Adapter1": {
      "Address": "00:1A:7D:DA:71:13",
      "Powered": true
    }
  },
  "/org/bluez/hci0/dev_12_34_56_78_9A_BC": {
    "org.bluez.Device1": {
      "Address": "12:34:56:78:9A:BC",
      "Name": "MyDevice",
      "Paired": false,
      "Connected": false
    }
  }
}
```
---

## Tooling and Setup

I used **sdbus-c++** for D-Bus communication and installed it using **vcpkg**:

```bash
vcpkg install sdbus-cpp
```

The project was configured using **CMake**, linking against sdbus-c++ via the vcpkg toolchain.

---

## Implementation Summary

* Connected to the **system D-Bus**
* Retrieved all BlueZ objects using `GetManagedObjects`
* Identified the Bluetooth adapter via `org.bluez.Adapter1`
* Started and stopped device discovery using `StartDiscovery` / `StopDiscovery`
* Filtered discovered devices using `org.bluez.Device1`
* Displayed devices and allowed user selection
* Paired and connected to devices using `Pair` and `Connect`

---

## Brute-Forcing Return Types Using ChatGPT

Handling D-Bus return types—especially from `GetManagedObjects`—was the biggest challenge due to deeply nested maps and variants.

To resolve this, I **used ChatGPT extensively to brute-force and validate return types**, iterating until:

* The compiler accepted the types
* They matched BlueZ’s documented signatures

In several places, I replaced explicit types with 'auto' wherever I could.

---

## Generic Property Access

To simplify property retrieval, I implemented a **template-based getter** that fetches D-Bus properties generically using `sdbus::Variant::get<T>()`.

---

## Conclusion

This project provided hands-on experience with:

* Bluetooth protocol fundamentals (ATT/GATT)
* BlueZ internals and D-Bus IPC
* Modern C++ templates
* Practical debugging using ChatGPT for type resolution

By combining documentation study, protocol understanding, and **ChatGPT-assisted brute-force debugging**, I successfully built a working Bluetooth discovery, pairing, and connection tool.

---
