# 🟢 S3XY Virtual Button (ESP32)

This is a simple ESP32 sketch that turns your dev board into a virtual *S3XY Button* — a BLE accessory that mimics Enhance Auto’s real button (`ENH_BTN`) device.

You can:
- Pair it with your Tesla Gen 2 S3XY Commander
- Emulate single click, long press, or double click actions
- Add your own automation logic easily in `main.cpp`

> ⚠️ All BLE, pairing, and hex protocol details are abstracted away. You only deal with simple functions like `s3xy_send_single()` — ideal for beginners or tinkerers.

---

## ESP32-C3 Super Mini fork

This fork adapts the project for the **ESP32-C3 Super Mini** board, using its onboard BOOT button as the physical S3XY button. Upstream project: [Beat-YT/s3xy-virtual-button](https://github.com/Beat-YT/s3xy-virtual-button) (MIT License).

- Onboard BOOT button: **GPIO9**, active-low, internal pull-up, 30 ms debounce
- Onboard blue LED: **GPIO8**, active-low (slow blink = advertising, solid = connected, blink feedback on send)
- Gestures: single click, double click (350 ms window), long press (700 ms)
- Build: `pio run -e esp32-c3-supermini` (PlatformIO platform pinned to `espressif32@6.12.0`, because newer Arduino-ESP32 cores removed the classic BLE API header `BLE2902.h` used by upstream)
- Prebuilt firmware is attached to the GitHub Release: flash the merged image at `0x0`, or the app image at `0x10000`
- Full flashing and pairing guide (Chinese): [docs/esp32-c3-supermini-zh.md](docs/esp32-c3-supermini-zh.md)
- Status: flashed and tested successfully on real hardware (2026-12-13) — pairing with the Commander and single/double/long-press actions work

Note: holding BOOT while powering up enters download mode; after a normal boot it works as a regular button. Test in a parked car before using it on the road.

---

## 📦 Why I Made This

One night I got fed up with the S3XY Commander and expensive buttons.  
I wanted automation. Triggers. Scripts. Control.

Instead, I got a blinking LED and manual presses.

So I reverse-engineered it.

In a day.

This repo is the result.

---

## 🔍 What It Does

The official S3XY Button is a BLE peripheral called `ENH_BTN`.  
When paired with the S3XY Commander (an ESP32-based receiver), it uses encrypted GATT notifications to trigger button actions.  

This project:
- Spoofs the button (same name, same UUIDs)
- Pairs securely with your Commander
- Responds to specific write commands
- Sends the correct BLE notify packets on demand

**Also:**  
The real button adds a ~300 ms delay before processing clicks when multiple actions (like double-click or long-press) are configured — likely to wait and see what you're doing.  
This version sends actions **instantly**. No lag. No guessing.

And yes, it’s fully compatible with the gen2 commander. Tested.

## 🔧 Pairing Procedure (Same as Real Button)

> 🆕 **Note:** The virtual button automatically enters pairing mode on power-up.

To pair it:
1. Power up your ESP32 running this sketch
2. It advertises as `ENH_BTN` and waits for a connection
3. On the S3XY Commander, go to the **Buttons menu → Add S3XY Button**
4. It will detect and bond with your ESP32 automatically
5. Once paired, the Commander will start sending encrypted BLE commands to your virtual button

You can now trigger `s3xy_send_single()` to activate accessories — exactly like the real hardware.

---

## 🔐 Security / Protocol Details

The Commander uses BLE Secure Connections with bonding (just like a real accessory would):
- 16-byte encryption key
- No passkey (Just Works pairing)
- Authentication level: `ESP_LE_AUTH_REQ_SC_BOND`
- Key exchange uses `ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK`

Once bonded, the Commander can securely read/write to the "ID" characteristic and subscribe to button notifications.

> 📝 "ID" isn't some official name — it's just what I called the `0x3d49` characteristic UUID.  
> The Commander writes to it to interact with the button — sending things like handshake checks, rename commands, and disconnect requests.

This sketch emulates the real button behavior:
- When the Commander writes `0xB6`, it replies with `C7 00 01` (firmware/version check?)
- When it writes `0xA1`, we disconnect (unpair)
- When it writes `A4 XX YY ZZ`, we send a rename response (used for S - E - X - Y button tags?)

All UUIDs and byte patterns were captured and decoded from real ENH_BTN ↔ Commander traffic.

> 🧪 Sniffing BLE traffic was done with nRF Connect + a rooted Android phone + wireshark


## 💡 Usage

Start with the provided `main.cpp` in the `src` folder. It's your playground.

```cpp
s3xy_on_connect(onConnected);       // your own LED blink, sound, etc
s3xy_on_disconnect(onDisconnected);

s3xy_send_single();                 // simulates tap (instant!)
s3xy_send_long();                   // simulates hold
s3xy_send_double();                 // simulates double tap
```
