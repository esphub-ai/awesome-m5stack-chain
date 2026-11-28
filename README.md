# awesome-m5stack-chain

EspHub projects and firmware examples for the **M5Stack Chain** series (`m5stack/chain-captain`, `m5stack/chain-dualkey`).

## Supported Boards

| Board ID | Model | SoC | Flash | PSRAM | `m5_board_id` |
|---|---|---|---|---|---|
| `m5stack/chain-captain` | M5Stack Chain Captain | `esp32s3` | 16 MB (Quad) | 8 MB (Octal) | `32` |
| `m5stack/chain-dualkey` | M5Stack Chain DualKey | `esp32s3` | 8 MB (Quad) | None | `147` |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| `factory-demo` | Chain DualKey Factory Demo | `m5stack/chain-dualkey` | `54214416-3177-45fb-914a-e4a2413eb5f7` |
| `xiaozhi` | XiaoZhi AI Voice Assistant | `m5stack/chain-captain` | `5a48110c-d42f-435e-97f5-ca40ef9727b0` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```
