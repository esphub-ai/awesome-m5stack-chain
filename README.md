# awesome-m5stack-chain

EspHub projects and firmware examples for the **M5Stack Chain** series (`m5stack/chain-captain`, `m5stack/chain-dualkey`).

## Supported Boards

| Board ID | Model | SoC | Flash | `m5_board_id` |
|---|---|---|---|---|
| `m5stack/chain-captain` | M5Stack Chain Captain | `esp32s3` | 16 MB (Quad) | `32` |
| `m5stack/chain-dualkey` | M5Stack Chain DualKey | `esp32s3` | 8 MB (Quad) | `147` |

## Projects

| Slug | Name | Boards | EspHub Project ID |
|---|---|---|---|
| `bar-graph` | Chain Captain Bar Graph | `m5stack/chain-captain` | `cf3057c5-02a1-4cbe-8a20-b712b6b8aff9` |
| `key-press` | Chain DualKey Key Press | `m5stack/chain-dualkey` | `00d7ef8d-c65f-4407-aefb-c4c4034d0104` |

## Local Validation & Build

```bash
npm run validate
npm test
python3 scripts/build.py --all --out dist
```
