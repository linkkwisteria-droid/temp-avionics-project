#pragma once
#include <stddef.h>
#include <stdint.h>

namespace avionics {

const size_t kSecretKeySize = 16;

// SipHash-2-4：用密碼算出 64 bit 驗證碼。沒有密碼的人算不出正確的驗證碼。
// 演算法與測試資料取自原作者的參考實作：https://github.com/veorq/SipHash
uint64_t sipHash24(const uint8_t (&key)[kSecretKeySize], const uint8_t* data, size_t length);

}  // namespace avionics
