#!/bin/bash

# 
# Clean and rebuild sick_scan_xd on Linux
# 

printf "\033c"
if [ -d ../../build_linux ] ; then rm -rf ../../build_linux ; fi

./make_linux.bash

