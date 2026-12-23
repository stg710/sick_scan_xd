REM 
REM Run a basic sick_generic_caller unittest on Windows 64 (standalone, no ROS required)
REM 

REM 
REM Start sopas test server
REM 

pushd ..\..\build_win64
python --version
start "python multiscan_sopas_test_server.py" cmd /k python ../test/python/multiscan_sopas_test_server.py --tcp_port=2111 --cola_binary=0
@timeout /t 3

REM 
REM Start sick_generic_caller with multiScan compact data format
REM 

start "sick_generic_caller" cmd /k .\Debug\sick_generic_caller.exe ../launch/sick_multiscan.launch hostname:=127.0.0.1 udp_receiver_ip:=127.0.0.1 scandataformat:=2
@timeout /t 3

REM 
REM Run pcapng player:
REM 

@echo.
@echo Playing pcapng-files to emulate multiScan
@echo.
python ../test/python/multiscan_pcap_player.py --pcap_filename=../test/emulator/scandata/20230607-multiscan-compact-v4-5layer.pcapng --udp_port=2115 --send_rate=10
@timeout /t 3

popd
@pause
