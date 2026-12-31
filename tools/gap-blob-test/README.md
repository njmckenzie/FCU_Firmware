# Fan gap EEPROM image test

Checks the packed EEPROM image for holdings **28408** and **28409**.
No STM8, no ST-LINK, and no flash.

```
cd tools/gap-blob-test
make run
```

Exit code 0 means the image round-trips, a blank or damaged image is rejected, and the blob address stays clear of the settings and fan-tune images.
