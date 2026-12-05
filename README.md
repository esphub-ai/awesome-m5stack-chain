# awesome-m5stack-chain

EspHub projects and firmware examples for the **M5Stack Chain** series (`m5stack/chain-captain`, `m5stack/chain-dualkey`).

## On EspHub

[EspHub](https://esphub.ai) gives coding agents such as Claude Code, Codex, and Cursor MCP tools to build, wirelessly OTA-flash, roll back, and remotely access ESP32 boards. The projects in this repository are published to the EspHub catalog and can be installed over the air.

- **Board pages:** [M5Stack Chain Captain](https://esphub.ai/boards/m5stack/chain-captain) · [M5Stack Chain DualKey](https://esphub.ai/boards/m5stack/chain-dualkey)
- **Project pages:** [Chain DualKey Factory Demo](https://esphub.ai/projects/chain-dualkey-factory-demo) · [Chain Candle](https://esphub.ai/projects/chain-candle) · [Chain Captain Factory Demo](https://esphub.ai/projects/chain-captain-factory-demo) · [Chain Snake](https://esphub.ai/projects/chain-snake) · [Claude Desktop Buddy](https://esphub.ai/projects/claude-desktop-buddy) · [Xiaozhi AI Voice Assistant](https://esphub.ai/projects/xiaozhi-ai-voice-assistant)
- **Compare:** [ESP32-S3 boards with display](https://esphub.ai/boards/best/esp32-s3-display) · [ESP32 boards for voice & AI assistants](https://esphub.ai/boards/best/esp32-voice-ai) · [Battery-powered ESP32 boards](https://esphub.ai/boards/best/esp32-battery)
- **Browse:** [All M5Stack boards](https://esphub.ai/boards/m5stack) · [All ESP32 boards](https://esphub.ai/boards) · [All projects](https://esphub.ai/projects)

## Supported Boards

| Board ID | Model | SoC | Flash | PSRAM | `m5_board_id` |
|---|---|---|---|---|---|
| `m5stack/chain-captain` | M5Stack Chain Captain | `esp32s3` | 16 MB (Quad) | 8 MB (Octal) | `32` |
| `m5stack/chain-dualkey` | M5Stack Chain DualKey | `esp32s3` | 8 MB (Quad) | None | `147` |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| [chain-candle](projects/chain-candle) | Chain Candle | `m5stack/chain-dualkey` | `ce20f14b-c169-4f1c-af8a-733e75947dc9` |
| [chain-page-turner](projects/chain-page-turner) | Chain Page Turner | `m5stack/chain-dualkey` | `477643f2-b5cf-4ba1-9a7f-b4b2d9262a81` |
| [chain-snake](projects/chain-snake) | Chain Snake | `m5stack/chain-dualkey` | `36aed920-316c-40ad-bd20-6156c71e0301` |
| `claude-desktop-buddy` | Claude Desktop Buddy | `m5stack/chain-dualkey` | `d42e027f-28ca-4f94-85b5-80a021173c76` |
| `factory-demo` | Chain DualKey Factory Demo | `m5stack/chain-dualkey` | `54214416-3177-45fb-914a-e4a2413eb5f7` |
| `xiaozhi` | XiaoZhi AI Voice Assistant | `m5stack/chain-captain` | `a75642a4-3cf4-4cd9-aace-cf740ed79418` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```

## Return to EspHub Bootloader

Hold the listed button while powering on the board. Keep it pressed until the application samples it at startup.

| Board | Button |
|---|---|
| `m5stack/chain-captain` | BtnB |
| `m5stack/chain-dualkey` | KEY2 (near the lanyard hole) |

For an in-app **Return to EspHub Bootloader** action, include `eh_agent.h` and call `eh_enter_bootloader()` after `eh_agent_start()` succeeds. The device restarts on success. If the call returns an error, report it in the application.
