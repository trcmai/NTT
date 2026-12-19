XSI_EX = $(VIVADO)/examples/xsim/verilog/xsi/counter
VIVADO  ?= /tools/Xilinx/2025.2.1/Vivado
N       ?= 8
TOP     ?= ntt_pipe
RTL     ?= ../operation.v ../butterfly.v ../ntt_pipeline.v
SNAP     = $(TOP)_N$(N)
DLL      = xsim.dir/$(SNAP)/xsimk.so
TB       = tb
CXXFLAGS = -std=c++17 -O2 -I$(VIVADO)/data/xsim/include



.PHONY: all run test clean

all: run

$(TB): tb.cc ntt.h xsi_loader.cpp xsi_loader.h xsi_shared_lib.h sim.hpp
	g++ $(CXXFLAGS) tb.cc xsi_loader.cpp -ldl -o $(TB)

$(DLL): $(RTL)
	$(VIVADO)/bin/xvlog $(RTL)
	$(VIVADO)/bin/xelab work.$(TOP) -generic_top "N=$(N)" -dll -s $(SNAP)

run: $(TB) $(DLL)
	LD_LIBRARY_PATH=$(VIVADO)/lib/lnx64.o ./$(TB) $(N) $(DLL)

test: $(TB)
	for n in 2 4 8 16 32; do $(MAKE) --no-print-directory run N=$$n || exit 1; done

clean:
	rm -rf xsim.dir $(TB) *.log *.jou *.pb

xsi_loader.cpp xsi_loader.h xsi_shared_lib.h:
	cp $(XSI_EX)/$@ .
