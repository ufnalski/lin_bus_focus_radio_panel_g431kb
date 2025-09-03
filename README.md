# Ford Focus Mk3 (2015) radio panel [STM32G431KB]
The part number is [BM5T18K811BA](https://allegro.pl/listing?string=bm5t18k811ba). A brute-force hack from my side.

![Ford Focus radio panel in action](/Assets/Images/ford_focus_mk3_radio_panel_in_action.jpg)
![Ford Focus radio panel PCB](/Assets/Images/ford_focus_mk3_radio_panel_pcb.jpg)
![Ford Focus radio panel frames](/Assets/Images/ford_focus_mk3_radio_panel_lin_frames.JPG)

> [!NOTE]
> Not all buttons are read over LIN bus. Also, not all LEDs are controlled via a LIN message. See the pinout below.

> [!NOTE]
> The radio panel is able to synchronize at 9600 baud as well as 10400 baud. I don't have the master device to verify its native baud rate. The Google AI Overview suggests that 9600 is used in some Ford cars, whereas 10400 is present in some Opel models. 

> [!IMPORTANT]
> The radio panel implements the classic checksum - the panel is a LIN 1.3 client. You can easily identify whether your device uses LIN 1.x or 2.x by triggering its response and comparing the last byte to the one calculated with the help of an online calculator, such as the one available [here](https://linchecksumcalculator.machsystems.cz/).

# Pinout

| Pin # | Signal                        |
|:-----:|:-----------------------------:|
| 1     | Red triangle (hazard) button  |
| 2     | Padlock (door lock) indicator |
| 5     | GND                           |
| 6     | Padlock (door lock) button    |
| 7     | LIN bus                       |
| 8     | 12 V                          |

![Ford Focus radio panel pinout](/Assets/Images/ford_focus_mk3_radio_panel_connector.jpg)

# Missing files?
Don't worry :slightly_smiling_face: Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32G4xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# What's inside?
* [MC33911G5AC LIN system basis chip with DC motor predriver](https://www.nxp.com/products/MC33911) (NXP, Freescale)
* [R5F2134 16-bit mictocontroller](https://www.digikey.pl/en/products/base-product/renesas-electronics-corporation/20/R5F2134/78439) (Renesas)

# Scanners
* [LIN bus RX scanner](https://github.com/ufnalski/lin_bus_rx_scanner_g431kb)
* [LIN bus TX scanner](https://github.com/ufnalski/lin_bus_tx_scanner_g431kb)

# Call for action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2025_dzien_otwarty_we/Dzien_Otwarty_WE_2025_Control_Engineering_for_Hobbyists.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them!

> [!WARNING]
> Human-machine interfaces - do try them at home :exclamation:

200+ challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned :sunglasses:
