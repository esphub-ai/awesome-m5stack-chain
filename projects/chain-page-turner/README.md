# Chain Page Turner

Turn pages on a PaperS3 running [sdcard-reader](https://github.com/esphub-ai/awesome-m5stack-paper/tree/main/projects/sdcard-reader) with the two built-in Chain DualKey keys. KEY1 goes to the previous page and KEY2 to the next page. On the reader's file list the keys change list pages.

Both devices must join the same Wi-Fi network. The DualKey broadcasts each press on UDP port 47391 and repeats it until the reader answers, so a press turns at most one page.

| Key lights | Meaning |
|---|---|
| Blue | Sending, or waiting while the reader turns the page |
| Green | The reader turned the page |
| Amber | The reader is at the first or last page |
| Red | No reader answered |

After joining Wi-Fi the DualKey looks for a reader for 20 seconds and flashes green twice when one answers.

## Diagnostics

The DualKey reports two EspHub events to help explain unexpected restarts:

- `page_turner.boot` gives the reset reason, battery and USB voltages, charger status and slide switch inputs. `previous` holds the uptime, time since the last key press, battery voltage and press counts recorded just before the restart. It is `null` after a power loss, because the record lives in RTC memory. A `power_on` reset that still carries `previous` means the 3.3 V rail dipped briefly without switching off.
- `page_turner.health` repeats the supply readings every 15 seconds with Wi-Fi signal strength, the transmit power ceiling (0.25 dBm steps; 40 is 10 dBm), free heap and press counts.
