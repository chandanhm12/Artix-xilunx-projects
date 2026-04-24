connect -url tcp:127.0.0.1:3121
targets -set -filter {jtag_cable_name =~ "Digilent JTAG-SMT2 210251946711" && level==0} -index 0
fpga -file D:/Xilunx_project/Somsheker_bit_file/Integration/integrationn_1/design_DDR_ALL_wrapper.bit
configparams mdm-detect-bscan-mask 2
targets -set -nocase -filter {name =~ "microblaze*#0" && bscan=="USER2"  && jtag_cable_name =~ "Digilent JTAG-SMT2 210251946711"} -index 0
rst -processor
targets -set -nocase -filter {name =~ "microblaze*#0" && bscan=="USER2"  && jtag_cable_name =~ "Digilent JTAG-SMT2 210251946711"} -index 0
dow D:/Xilunx_project/Somsheker_bit_file/Integration/integration_1/Debug/integration_1.elf
bpadd -addr &main
