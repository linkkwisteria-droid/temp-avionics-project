# P1b 航電外殼（草稿）

抽屜式圓筒：兩片板與電池鎖在滑軌上，滑軌和尾蓋是同一件，拆三顆螺絲就能整組抽出。**還沒列印過，也沒做過強度與防水測試。**

![外殼](exports/preview.png)

由上到下：滑軌與板子、組合後（外筒畫成半透明）、拆開的樣子。箭頭方向在左邊。

**目前的問題：太重。** 模型全長 157 mm，列印件以實心 PETG 計算約 75 g，重量預算只有 30 g。長度也要等 Q06。可以考慮的減重方向：縮短電池與板子的排列、只留滑軌並以箭身當外筒、改用更輕的 GPS。

| 檔案 | 零件 | 建議材料 |
|---|---|---|
| `tube` | 外筒，有氣壓計透氣孔與 LED 孔 | PETG 或 ASA |
| `tail_sled` | 尾蓋與滑軌 | PETG 或 ASA |
| `nose_cap` | 頭端蓋子 | PETG 或 ASA |
| `gasket` | 平面墊片，要印 2 片 | TPU |
| `usb_plug` | USB 開口的塞子 | TPU |
| `assembly.step` | 組裝圖，含電子零件的佔用空間，**不列印** | – |

不要用 PLA（怕熱）或含碳纖維的線材（會擋住 GPS 與 LoRa）。

## 改尺寸

1. 量實物，改 [params.py](params.py)。標「實測」的都要量。
2. 安裝 CAD 套件：`pip install cadquery`（用 Python 3.13）。
3. 執行 `python mechanical/p1b-enclosure/enclosure.py`。它會重新輸出 STEP 與 STL，並檢查零件有沒有互相卡到、能不能放進 50 mm 內徑。

## 列印前要確認

- [ ] 航電艙可用長度（Q06）
- [ ] 洞洞板角落孔、記憶卡凸出量、USB 插頭、GPS 的 SMA 座、電池、開關的實際尺寸
- [ ] 先印 10 mm 長的外筒試配合度，再調 `FIT`
- [ ] 外殼怎麼固定在箭身上，由結構組決定，目前**沒有**固定孔
- [ ] 透氣孔內側貼 ePTFE 膜（D13），箭身也要有通氣孔
- [ ] 全部秤重，填入 [weight-budget.csv](../../docs/weight-budget.csv)
