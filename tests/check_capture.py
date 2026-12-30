"""Check the complete synthetic record test output on stdin."""
import sys

lines = iter(sys.stdin.read().splitlines())
for _ in range(2):
    assert next(lines) == "error: no valid capture"
for mode in ("pair", "adc0", "adc1"):
    assert next(lines) == "capture total=512 nominal_sps=384000 dma_us=0 ticks=188/375"
    if mode == "pair":
        assert next(lines) == "adc0 n=256 min=0 max=510 mean=255.00"
        assert next(lines) == "adc1 n=256 min=4095 max=4095 mean=4095.00"
        assert next(lines) == "pair,adc0,adc1"
        for i in range(256):
            assert next(lines) == f"{i},{2*i},4095"
    else:
        assert next(lines) == f"{mode} n=512 min=0 max=4095 mean=2175.00"
        assert next(lines) == f"sample,{mode}"
        for i in range(512):
            assert next(lines) == f"{i},{4095 if i % 2 else i}"
    assert next(lines) == "end"
assert next(lines, None) is None
print("Record checks passed")
