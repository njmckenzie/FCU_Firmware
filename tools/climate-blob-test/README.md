# Climate EEPROM image test

Checks the packed EEPROM image for holdings **28401–28404**, **28410–28419**, and **28508**.
No STM8, no ST-LINK, and no flash.

```
cd tools/climate-blob-test
make run
```

Exit code 0 means the image round-trips, a blank or damaged image is rejected, valve minimum on and off times stay at 300 seconds when they were never saved, an oversized saved valve timer is clamped to 3600 seconds while the other settings are kept, and the blob address stays clear of the earlier EEPROM images.
