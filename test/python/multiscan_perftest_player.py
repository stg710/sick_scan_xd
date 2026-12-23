"""
    multiScan test player sends packets via UDP over localhost to emulate a multiscan for performance tests.
"""

import argparse
import pathlib
import socket
import time
import zipfile

# Force a delay by active polling. Brute-force alternative if timing in time.sleep is not accurate enough
def forced_delay(seconds):
    timestamp_end = time.perf_counter() + seconds
    while time.perf_counter() < timestamp_end:
        pass

# Reads the recorded datagrams: each datagram follows its length (4 byte, little endian)
def read_payloads(name):
    with zipfile.ZipFile(pathlib.Path(__file__).with_name("multiscan_perftest_payload.zip")) as archive:
        data = archive.read(name)
    payloads, pos = [], 0
    while pos < len(data):
        size = int.from_bytes(data[pos:pos + 4], "little")
        payloads.append(data[pos + 4:pos + 4 + size])
        pos += 4 + size
    return payloads

if __name__ == "__main__":

    udp_port = 2115 # UDP port to send msgpack datagrams
    udp_send_rate = 10000 # send rate in udp packets per second, or udp_send_rate = 0 for max. rate
    udp_force_delay = 0.0 # delay between udp packets in second using a brute-force while loop, i.e. a sleep with 100% cpu usage, only for performance tests with 2 computers (default: 0, i.e. not active)
    udp_prompt = 0 # prompt for key press after sending each udp packet (debugging only)
    udp_dst_ip = "127.0.0.1" # localhost by default: the driver accepts udp data only from its hostname unless udp_accept_any_sender is set
    num_echos = 1
    num_repetitions = 1
    verbose = 0

    arg_parser = argparse.ArgumentParser()
    arg_parser.add_argument("--udp_port", help="udp port", default=udp_port, type=int)
    arg_parser.add_argument("--send_rate", help="udp send rate in udp packets per second or 0 for max. rate", default=udp_send_rate, type=int)
    arg_parser.add_argument("--force_delay", help="delay between udp packets in second using a brute-force while loop, i.e. a sleep with 100% cpu usage, only for performance tests with 2 computers", default=udp_force_delay, type=float)
    arg_parser.add_argument("--echos", help="number of echos, 1 or 3", default=num_echos, type=int)
    arg_parser.add_argument("--prompt", help="prompt for key press after sending each udp packet (debugging only)", default=udp_prompt, type=int)
    arg_parser.add_argument("--dst_ip", help="udp destination ip, default: 127.0.0.1, or e.g. <broadcast>", default=udp_dst_ip, type=str)
    arg_parser.add_argument("--repeat", help="number of repetitions", default=num_repetitions, type=int)
    arg_parser.add_argument("--verbose", help="print verbose messages", default=verbose, type=int)
    cli_args = arg_parser.parse_args()
    udp_port = cli_args.udp_port
    udp_send_rate = cli_args.send_rate
    udp_force_delay = cli_args.force_delay
    udp_prompt = cli_args.prompt
    udp_dst_ip = cli_args.dst_ip
    num_echos = cli_args.echos
    num_repetitions = cli_args.repeat
    verbose = cli_args.verbose
    
    # Init raw data
    print("multiscan_pcap_player: initialization ...")
    # 3 echos, or 1 echo (last echo only, echo filter activated)
    blocks_payload = read_payloads("echos_3.bin" if num_echos == 3 else "echos_1.bin")

    # Init udp sender
    udp_sender_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP) # UDP socket
    udp_sender_socket.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1) # Enable broadcasting mode
    print("multiscan_pcap_player: sending {} udp packets on udp port {}, send_rate={}".format(len(blocks_payload), udp_port, udp_send_rate))
   
    # Send udp raw data
    for repeat_cnt in range(num_repetitions):    
        for block_cnt, payload in enumerate(blocks_payload):
            # Send payload
            if verbose > 0 or udp_prompt > 0:
                print("pcap message {}: sending {} byte (udp {}:{})".format(block_cnt, len(payload), udp_dst_ip, udp_port))
                if udp_prompt > 0:
                    if payload.find(b'\x02\x02\x02\x02') >= 0:
                        time.sleep(0.1)
                        input("pcap message {}: press ENTER to send {} byte >".format(block_cnt, len(payload)))
            udp_sender_socket.sendto(payload, (udp_dst_ip, udp_port))
            # Send next message with configured rate
            if udp_send_rate > 0:
                time.sleep(1.0 / udp_send_rate)
            elif udp_force_delay > 0: # brute force delay, for performance tests on 2. PC only
                forced_delay(udp_force_delay)
    print("multiscan_pcap_player finished.")
