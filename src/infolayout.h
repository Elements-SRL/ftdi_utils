#ifndef INFOLAYOUT_H
#define INFOLAYOUT_H

/*! \file infolayout.h
 *  \brief Decoder of the "ELNF" info block, layout 1, written by nvmtool (peripheralGUI).
 *
 *  Reference: peripheralGUI/docs/info-format.md, decodeInfo() in peripheralGUI/core/src/info.cpp.
 *  The block starts at offset 0 of the info region:
 *  - FTDI: user area of the 93LC56 EEPROM (payloadKind 1, 30 bytes);
 *  - Opal Kelly: sector 16 of the system flash, 0x100000 (payloadKind 2, 42 bytes).
 *
 *  All values are little endian:
 *
 *  | Offset | Type       | Field                                                      |
 *  |--------|------------|------------------------------------------------------------|
 *  | 0      | u8[4]      | magic 45 4C 4E 46 ("ELNF")                                 |
 *  | 4      | u16        | layoutVersion = 1                                          |
 *  | 6      | u16        | payloadLength: FTDI 16, Opal Kelly 28                      |
 *  | 8      | u8         | payloadKind: 1 = FTDI, 2 = Opal Kelly                      |
 *  | 9      | u8         | reserved                                                   |
 *  | 10..21 | u16 x 6    | productVersion, productSubversion, fwMajor, fwMinor,       |
 *  |        |            | fwPatch, protocol                                          |
 *  | 22     | u8 x 4     | FTDI: maintenanceChannel, fpgaModel, masterFlash,          |
 *  |        |            | hasCalEeprom                                               |
 *  | 22     | char[16]   | Opal Kelly: secondarySerial, printable ASCII, 0x00 padding |
 *  | 10+len | u32        | CRC-32/ISO-HDLC (zlib) of [0, 10 + payloadLength)          |
 *
 *  Pure functions on a byte buffer: no windows.h, FTD2XX or FrontPanel, so they can be tested
 *  without hardware. Only decoding: nothing here writes the block.
 */

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "ftdi_utils_global.h"

namespace InfoLayout {

inline constexpr uint8_t Magic[4] = {0x45, 0x4C, 0x4E, 0x46};  /*!< "ELNF" */
inline constexpr uint16_t LayoutVersion = 1;                    /*!< The only layout this decoder knows */

inline constexpr size_t HeaderSize = 10;
inline constexpr size_t CommonPayloadSize = 12;
inline constexpr size_t FtdiPayloadSize = CommonPayloadSize + 4;
inline constexpr size_t OpalKellyPayloadSize = CommonPayloadSize + 16;
inline constexpr size_t CrcSize = 4;
inline constexpr size_t SecondarySerialLength = 16;
inline constexpr size_t FtdiBlockSize = HeaderSize + FtdiPayloadSize + CrcSize;             /*!< 30 */
inline constexpr size_t OpalKellyBlockSize = HeaderSize + OpalKellyPayloadSize + CrcSize;   /*!< 42 */

enum class PayloadKind : uint8_t {
    Ftdi = 1,
    OpalKelly = 2
};

enum class Status {
    Valid,      /*!< Magic present and block valid: the fields can be used */
    NotPresent, /*!< No magic at offset 0 (or a region shorter than the magic): try the legacy layout */
    Invalid     /*!< Magic present but the block is not valid: see Result::problem */
};

/*! \brief FTDI hardware parameters, raw codes. Unknown codes are kept and do not invalidate the block. */
struct FtdiHwFields {
    uint8_t maintenanceChannel = 0; /*!< 0 = A, 1 = B */
    uint8_t fpgaModel = 0;
    uint8_t masterFlash = 0;
    uint8_t hasCalEeprom = 0;
};

/*! \brief Decoded fields. productVersion and productSubversion are u16 on disk. */
struct Fields {
    uint16_t layoutVersion = 0;
    uint16_t productVersion = 0;
    uint16_t productSubversion = 0;
    uint16_t fwMajor = 0;
    uint16_t fwMinor = 0;
    uint16_t fwPatch = 0;
    uint16_t protocol = 0;
    FtdiHwFields ftdi;              /*!< payloadKind 1 only */
    std::string secondarySerial;    /*!< payloadKind 2 only, without the padding */
};

struct Result {
    Status status = Status::NotPresent;
    Fields fields;          /*!< Meaningful only when status == Status::Valid */
    std::string problem;    /*!< Status::Invalid only: why the block was rejected */
};

/*! \brief CRC-32/ISO-HDLC, the same as zlib's crc32(): reflected polynomial 0xEDB88320,
 *  init and xorout 0xFFFFFFFF. crc32("123456789") = 0xCBF43926. */
FTDIUTILSSHARED_EXPORT uint32_t crc32(std::span<const uint8_t> data);

/*! \brief Size of the whole block (header + payload + CRC) for a payload kind. */
FTDIUTILSSHARED_EXPORT size_t blockSize(PayloadKind kind);

/*! \brief Decodes the block at offset 0 of an info region.
 *  \param region Content of the info region; may be shorter or longer than the block. Bytes after
 *  the block are ignored. A short region never causes reads outside its bounds.
 *  \param expected Payload kind of the device the region was read from.
 *  The checks follow decodeInfo() of nvmtool: magic, region too small for the header, layout
 *  version, payload kind, payload length, region too small for the block, CRC, then (Opal Kelly)
 *  the padding and the characters of the secondary serial. The reserved byte is not checked. */
FTDIUTILSSHARED_EXPORT Result decode(std::span<const uint8_t> region, PayloadKind expected);

/*! \brief "Valid", "NotPresent" or "Invalid". */
FTDIUTILSSHARED_EXPORT const char * toString(Status status);

} // namespace InfoLayout

#endif // INFOLAYOUT_H
