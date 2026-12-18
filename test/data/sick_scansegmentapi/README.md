# SICK ScanSegmentAPI sample segments

These files are copied unchanged from `tests/sample_files` of SICK AG's
[ScanSegmentAPI](https://github.com/SICKAG/ScanSegmentAPI) at commit `8ee5ad75803a5c7d0ab4bfbf86a0b688181b0e65`.
They are distributed under the MIT license in [LICENSE](LICENSE).

According to SICK, the samples are artificially generated and contain no real
sensor data. Each file holds one segment:

| File | Format | Content |
| --- | --- | --- |
| `sample.msgpack` | msgpack payload without framing or CRC | 2 scans, 10 beams x 2 echos |
| `sample.compact` | Compact telegram type 1, including STX and CRC | 2 scans, 10 beams x 2 echos |
| `sample_30deg.msgpack` | msgpack payload without framing or CRC | 16 scans, 30 beams x 3 echos |
| `sample_30deg.compact` | Compact telegram type 1, including STX and CRC | 16 scans, 30 beams x 3 echos |

`sample.*`: segment counter 666, frame number 999, telegram counter 333,
transmit timestamp 444, sender id 555. Scan 1 (module id 54) covers 0 to 9
degrees at 1 degree resolution with distance 123.456 and RSSI 0.321 for all
beams. Scan 2 (module id 56) covers 90 to 99 degrees with distance 456.123 and
RSSI 0.678.

`sample_30deg.*`: 16 scans with numbers 1 to 16, module id 0, and the
reflector bit set for every beam.

`test/src/sick_scansegment_xd/scansegment_sample_test.cpp` parses these files,
and `test/python/native_regression.py` sends them to the driver over UDP.
