# Embedded Systems — Home Appliances Control Project

The prototype lets a phone control and monitor a small home through the
TM4C123GH6PM board, over Bluetooth (HC-05).

* Switch a 220 V lamp on/off (relay in parallel with the manual switch)
* Switch a power plug on/off
* Show door status from a magnetic door switch
* Show room temperature (LM35), refreshed every second
* Temperature limit set from the app, with an alert above it
* Log of every door opening/closing, timestamped by the app

## Repository layout

| Folder       | Contents |
|--------------|----------|
| `firmware/`  | TM4C123GH6PM firmware (C). Pin map, protocol and build steps are in [`firmware/README.md`](firmware/README.md). |
| `mobile-app/` | MIT App Inventor app (`HomeControl.aia`). See [`mobile-app/README.md`](mobile-app/README.md). |
