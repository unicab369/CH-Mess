https://unicab369.github.io/CH-Mess/web/ch-picker/

https://efo.ru/storage/vendors/WCH/Product%20Selection%20Manual.pdf


brew install dfu-util
dfu-util -l

1. unplug USB from Easy PDK programmer
2. on Easy PDK programmer PRESS AND KEEP HOLDING THE BUTTON
3. WHILE STILL HOLDING THE BUTTON connect USB
4. ONLY AFTER USB is connected release the button
5. EXECUTE:
   dfu-util -d 0483:df11 -a "@Internal Flash  /0x08000000/064*0002Kg" --dfuse-address 0x08000000 -D EASYPDKPROG.dfu

dfu-util -d 0483:df11 -a 0 --dfuse-address 0x08000000 -D Firmware/source/build/EASYPDKPROG.dfu

./easypdkprog list

brew install --cask gcc-arm-embedded
make clean
make

brew install sdcc
Then, in the BlinkLED folder, build again:
make clean
make DEVICE=PFS154 build

./easypdkprog --nocalibrate -n PFC151 write BlinkLED/.output/BlinkLED_PFS154.ihx
./easypdkprog --runvdd=4.0 start
./easypdkprog --verbose probe