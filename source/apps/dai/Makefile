include ../../environment/system.make
APPNAME = dai
CPU_DEBUGGER = 1                                                                # The 8080 debugger, on F10
#
#       The firmware's ROMs (rom-source/fixed.bin, fixed_patched.bin, bank0.bin to bank3.bin :
#       built from the source there, and committed) and the character ROM (documents/character.bin)
#       are built in, as C arrays, by bin2c.py.
#
ROMSOURCES = $(CURDIR)/character_rom.c $(CURDIR)/fixed_rom.c $(CURDIR)/fixed_patched_rom.c $(CURDIR)/bank0_rom.c $(CURDIR)/bank1_rom.c $(CURDIR)/bank2_rom.c $(CURDIR)/bank3_rom.c
RUNDEPS = $(ROMSOURCES)
include $(BUILDENVDIR)board.make

$(CURDIR)/character_rom.c: $(ROOTDIR)../documents/character.bin $(ROOTDIR)scripts/bin2c.py
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ characterRom

$(CURDIR)/%_rom.c: $(ROOTDIR)../rom-source/%.bin $(ROOTDIR)scripts/bin2c.py
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ $*Rom

prepare: $(ROMSOURCES)
emulator: $(ROMSOURCES)
