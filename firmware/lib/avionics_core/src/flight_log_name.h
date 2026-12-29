#pragma once

namespace avionics {

// 是不是我們自己的飛行紀錄檔名：FLT 加四位數字加 .CSV，前面沒有斜線。
// 網頁送來的檔名一定要先檢查，否則別人可以指定其他檔案。
bool isFlightLogName(const char* name);

}  // namespace avionics
