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

suported chips

MCU390   (0xC31): OTP  : 2048 (14 bit), RAM: 128 bytes (RO)
PFC151   (0xCA7): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFC154   (0x34A): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFC161   (0xCA7): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFC232   (0xBA8): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFS121   (0xCA6): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFS122   (0xCA6): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFS123   (0xD44): FLASH: 3072 (15 bit), RAM: 256 bytes 
PFS154   (0x542): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFS172   (0xCA6): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFS172B  (0xCA6): FLASH: 2048 (14 bit), RAM: 128 bytes 
PFS173   (0xD44): FLASH: 3072 (15 bit), RAM: 256 bytes 
PFS173B  (0xD44): FLASH: 3072 (15 bit), RAM: 256 bytes 
PMC131   (0xC83): OTP  : 1536 (14 bit), RAM:  88 bytes (RO)
PMC251   (0x058): OTP  : 1024 (16 bit), RAM:  59 bytes (RO)
PMC271   (0xA58): OTP  : 1024 (16 bit), RAM:  64 bytes (RO)
PMS131   (0xC83): OTP  : 1536 (14 bit), RAM:  88 bytes (RO)
PMS132   (0x109): OTP  : 2048 (14 bit), RAM: 128 bytes (RO)
PMS132B  (0x109): OTP  : 2048 (14 bit), RAM: 128 bytes (RO)
PMS133   (0xC19): OTP  : 4096 (15 bit), RAM: 256 bytes (RO)
PMS134   (0xC19): OTP  : 4096 (15 bit), RAM: 256 bytes (RO)
PMS150C  (0xA16): OTP  : 1024 (13 bit), RAM:  64 bytes 
PMS150G  (0x639): OTP  : 1024 (13 bit), RAM:  64 bytes 
PMS152   (0xA27): OTP  : 1280 (14 bit), RAM:  80 bytes 
PMS154B  (0xE06): OTP  : 2048 (14 bit), RAM: 128 bytes 
PMS154C  (0xE06): OTP  : 2048 (14 bit), RAM: 128 bytes 
PMS15A   (0xA16): OTP  : 1024 (13 bit), RAM:  64 bytes 
PMS15B   (0x639): OTP  : 1024 (13 bit), RAM:  64 bytes 
PMS171B  (0xD36): OTP  : 1536 (14 bit), RAM:  96 bytes 
PMS271   (0xA58): OTP  : 1024 (16 bit), RAM:  64 bytes (RO)