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
