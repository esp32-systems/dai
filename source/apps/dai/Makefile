include ../../environment/system.make
APPNAME = dai
#
#       The character ROM (documents/nch.bin) is built in, as a C array. The firmware's
#       ROMs (rom-source/*.bin) join it with the machine, in step 3 of the plan.
#
ROMSOURCES = $(CURDIR)/nch_rom.c
RUNDEPS = $(ROMSOURCES)
include $(BUILDENVDIR)board.make

$(CURDIR)/nch_rom.c: $(ROOTDIR)../documents/nch.bin $(ROOTDIR)scripts/bin2c.py
	$(PYTHON) $(ROOTDIR)scripts/bin2c.py $< $@ nchRom

prepare: $(ROMSOURCES)
emulator: $(ROMSOURCES)
