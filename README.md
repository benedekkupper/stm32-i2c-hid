# HID over I2C demonstration

This project demonstrates how HID over I2C can be used as a flexible protocol between a Linux SoC and an STM32 MCU.
When enumerated by the kernel, the MCU is treated as 3 separate virtual devices: a keyboard, a mouse
and a raw HID device. The number and purpose of the virtual devices is defined by the descriptors
sent by the MCU.
The demo code sends CAPS_LOCK key events when the user button on the development board is pressed,
and lights up an LED when the CAPS_LOCK LED is activated from the host.

## Built on c2usb

This is a plain STM32CubeMX generated CMake project, with the HID over I2C functionality
provided by the [c2usb] library (included as a git submodule):
- the HID over I2C protocol implementation, the device side of the HID over I2C specification
- the transport independent HID application API, also used for USB and BLE HID in c2usb
- the [STM32 I2C target driver][c2usb-stm32], which operates the I2C peripheral with DMA transfers
  through the STM32Cube HAL, using the STM32CubeMX generated configuration

So this project only contains the HID application ([hid/demo_app.cpp](stm32-i2c-hid/hid/demo_app.cpp))
and the board specific glue code ([i2c_hid_config.cpp](stm32-i2c-hid/i2c_hid_config.cpp)).

### Zephyr support

c2usb also supports HID over I2C in [Zephyr RTOS][zephyr] applications, where the I2C target is configured
in the devicetree. See the [i2c-hid-keyboard][c2usb-zephyr-example] example, which runs on the same board,
with the same wiring.

## Hardware

This code is built for and tested on an [32F072BDISCOVERY][32F072BDISCOVERY] kit, as this is a low cost MCU line,
and the board has a separate connector for I2C communication.

| Signal | Pin | Notes |
| ------ | --- | ----- |
| I2C SCL | PB10 | I2C2, external pull-ups are required |
| I2C SDA | PB11 | |
| INT | PC5 | active low interrupt line towards the host |
| CAPS_LOCK LED | PC6 | LD3 |
| Button | PA0 | B1 user button |

The device responds at I2C address `0x0a`, with its HID descriptor at register `0x0001`.

## Building

Fetch the submodules, then build with CMake, using the `arm-none-eabi` GCC toolchain:

```shell
git submodule update --init
cmake --preset Release
cmake --build --preset Release
```

The other dependencies of c2usb are fetched by CMake during configuration.

## Porting

Porting this code within the STM32 product line is minimal effort, since the implementation
interacts with the hardware via the HAL library.
Replace the current STM32CubeMX configuration with your choice of device,
and generate the new CMake project with it.
See the [c2usb STM32 driver documentation][c2usb-stm32] for the STM32CubeMX configuration requirements.

Porting this code to another MCU type requires implementing the `i2c::slave` interface of [c2usb]
to interact with the I2C and GPIO FW of your choice of silicon.

## Customizing the HID application

You can easily extend the HID functionality by modifying the report descriptor and adapting the app code.
Either find the existing application and usages in the HID usage tables,
or define your own vendor-specific usage page(s) - even by adding them to your [hid-usage-tables] fork.
The [hid-rp] library allows you to perform compile-time verification of the report descriptor,
helping you avoid some mistakes. This verification isn't all-encompassing,
and it relies on C++ exceptions. That's why there is a separate CMake target, that compiles the related source file
for verification with exceptions enabled. Exceptions are disabled in the firmware to be flashed itself.

## Host configuration

This project is tested with a Raspberry Pi 400, please refer to [this guide][raspberry-guide] on how to
configure a Linux kernel to use HID over I2C.
The device is described in the host's devicetree as follows (adjust the interrupt GPIO to your wiring):

```dts
i2c-hid-device@a {
    compatible = "hid-over-i2c";
    reg = <0x0a>;
    hid-descr-addr = <0x0001>;
    interrupts-extended = <&gpio 27 IRQ_TYPE_LEVEL_LOW>;
};
```


[32F072BDISCOVERY]: https://www.st.com/en/evaluation-tools/32f072bdiscovery.html
[hid-usage-tables]: https://github.com/IntergatedCircuits/hid-usage-tables
[hid-rp]: https://github.com/IntergatedCircuits/hid-rp
[c2usb]: https://github.com/IntergatedCircuits/c2usb
[c2usb-stm32]: https://github.com/IntergatedCircuits/c2usb/tree/main/c2usb/i2c/vendor/stm32
[c2usb-zephyr-example]: https://github.com/IntergatedCircuits/c2usb/tree/main/zephyr/examples/i2c-hid-keyboard
[zephyr]: https://www.zephyrproject.org/
[raspberry-guide]: https://github.com/NordicPlayground/nrf52-i2c-hid-demo/blob/master/Raspbian/Raspbian_HID-Over-I2C_README.md
