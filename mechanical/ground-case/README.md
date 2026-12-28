# 地面站手提箱（草稿）

把地面站、雲台、火箭航電架與錄影酬載放進一個小手提箱。**還沒有買箱子，也沒有加工過。**

![排列預覽](exports/preview.png)

| 檔案 | 用途 |
|---|---|
| `params.py` | 所有尺寸。標「官方」的取自 Pelican 1170 產品頁，其他是「估計」 |
| `case.py` | 產生模型、檢查干涉。有干涉就不輸出 |
| `exports/panel.dxf` | 面板，交給雷射切割 |
| `exports/panel.step` | 面板 3D 檔 |
| `exports/post.stl` | 面板支柱，要印 5 支 |
| `exports/ground-case.step` | 整箱排列 |

## 面板要雷射切割

面板是 258.7 × 91.9 × 3 mm，比常見 3D 印表機的平台長，所以用 3 mm 壓克力切割。

**加工前一定要做：**

1. 買齊箱子與面板零件，用卡尺量開孔直徑與深度。
2. 改 `params.py`，重新執行 `case.py`，確認沒有干涉。
3. 用紙印出 1:1 面板，放進箱子試一次。

## 設計理由

- 面板立在 5 支柱子上，不在箱子上鑽孔，才不會破壞防水。
- 天線放在蓋子裡，使用時再拿出來裝上雲台。
- 雲台使用時放在箱外，用 GX12 接頭連接，轉動時才不會打到箱蓋。
- **e-match 與發動機不放進這個箱子**，要分開存放。

## 重新產生

需要 [CadQuery](https://cadquery.readthedocs.io/)：

```
python mechanical/ground-case/case.py
```
