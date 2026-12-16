include ../../environment/system.make
APPNAME = dai
#
#       The firmware's ROMs (rom-source/fixed.bin, fixed_patched.bin, bank1.bin, bank2.bin :
#       built from the source there, and committed) and the character ROM (documents/nch.bin)
#       are built in, as C arrays, by bin2c.py.
#
ROMSOURCES = $(CURDIR)/nch_rom.c $(CURDIR)/fixed_rom.c $(CURDIR)/fixed_patched_rom.c $(CURDIR)/bank1_rom.c $(CURDIR)/bank2_rom.c
RUNDEPS = $(ROMSOURCES)
include $(BUILDENVDIR)board.make

$(CURDIR)/nch_rom.c: $(ROOTDIR)../documents/nch.bin $(ROOTDIR)scripts/bin2c.py
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ nchRom

$(CURDIR)/%_rom.c: $(ROOTDIR)../rom-source/%.bin $(ROOTDIR)scripts/bin2c.py
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ $*Rom

prepare: $(ROMSOURCES)
emulator: $(ROMSOURCES)
