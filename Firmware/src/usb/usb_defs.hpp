#pragma once

#include <cstdint>

// USB の共通定義 (USB 2.0 の標準リクエスト・ディスクリプタ)
namespace usb {

constexpr std::uint8_t kEp0Size = 64;  // EP0 最大パケット (フルスピード / ハイスピード共通)
constexpr std::uint8_t kEpDirIn = 0x80;

// エンドポイントアドレス (bit7 = 方向 IN)
constexpr bool ep_is_in(std::uint8_t ep) { return (ep & kEpDirIn) != 0; }

enum class EpType : std::uint8_t { kControl = 0, kIsochronous = 1, kBulk = 2, kInterrupt = 3 };

struct SetupPacket {
    std::uint8_t request_type;
    std::uint8_t request;
    std::uint16_t value;
    std::uint16_t index;
    std::uint16_t length;

    bool is_in() const { return (request_type & 0x80) != 0; }  // デバイス → ホスト
    unsigned type() const { return (request_type >> 5) & 3; }   // 0:標準 1:クラス 2:ベンダ
    unsigned recipient() const { return request_type & 0x1F; }  // 0:デバイス 1:インターフェース 2:エンドポイント
};

constexpr unsigned kReqTypeStandard = 0;
constexpr unsigned kReqTypeClass = 1;
constexpr unsigned kReqTypeVendor = 2;

constexpr unsigned kRecipientDevice = 0;
constexpr unsigned kRecipientInterface = 1;
constexpr unsigned kRecipientEndpoint = 2;

// 標準リクエスト (bRequest)
enum StdRequest : std::uint8_t {
    kGetStatus = 0,
    kClearFeature = 1,
    kSetFeature = 3,
    kSetAddress = 5,
    kGetDescriptor = 6,
    kGetConfiguration = 8,
    kSetConfiguration = 9,
    kGetInterface = 10,
    kSetInterface = 11,
};

// ディスクリプタタイプ
enum DescType : std::uint8_t {
    kDescDevice = 1,
    kDescConfig = 2,
    kDescString = 3,
    kDescInterface = 4,
    kDescEndpoint = 5,
    kDescDeviceQualifier = 6,
    kDescInterfaceAssoc = 11,
    kDescCsInterface = 0x24,
    kDescCsEndpoint = 0x25,
};

constexpr std::uint16_t kLangIdEnglishUs = 0x0409;

// 16bit 値のリトルエンディアン 2 バイト展開 (ディスクリプタ配列用)
#define USB_LE16(v) static_cast<std::uint8_t>((v) & 0xFF), static_cast<std::uint8_t>(((v) >> 8) & 0xFF)
#define USB_LE32(v) USB_LE16((v) & 0xFFFF), USB_LE16(((v) >> 16) & 0xFFFF)

}  // namespace usb
