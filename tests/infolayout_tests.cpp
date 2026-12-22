/*! \file infolayout_tests.cpp
 *  \brief Decoder of the "ELNF" info block (infolayout.h) and choice of the FTDI tuple between the
 *  block and the legacy words (FtdiEeprom56::selectDeviceTuple). No device needed.
 */

/*! infolayout.h first: it must compile on its own, without windows.h or FTD2XX */
#include "infolayout.h"
#if defined(_WINDOWS_) || defined(_FTD2XX_H_) || defined(FTD2XX_H)
#error "infolayout.h must not depend on windows.h or ftd2xx.h"
#endif

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "ftdieeprom56.h"
#include "test_common.h"

using ftditest::check;
using Bytes = std::vector <uint8_t>;
using namespace InfoLayout;

namespace {

/*! FTDI, 10/24, fw 1.2.3, protocol 5, hw 1/4/2/1 (30 bytes), CRC computed with zlib */
const Bytes FtdiVector = {
    0x45, 0x4C, 0x4E, 0x46, 0x01, 0x00, 0x10, 0x00, 0x01, 0x00, 0x0A, 0x00, 0x18, 0x00, 0x01, 0x00,
    0x02, 0x00, 0x03, 0x00, 0x05, 0x00, 0x01, 0x04, 0x02, 0x01, 0x21, 0x22, 0xBA, 0x64
};

/*! Opal Kelly, 15/3, fw 7.1.2, protocol 2, serial "SN-0042" (42 bytes), CRC computed with zlib */
const Bytes OkVector = {
    0x45, 0x4C, 0x4E, 0x46, 0x01, 0x00, 0x1C, 0x00, 0x02, 0x00, 0x0F, 0x00, 0x03, 0x00, 0x07, 0x00,
    0x01, 0x00, 0x02, 0x00, 0x02, 0x00,
    0x53, 0x4E, 0x2D, 0x30, 0x30, 0x34, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xC0, 0xB4, 0x19, 0x2C
};

uint32_t storedCrc(const Bytes &block, size_t offset) {
    return (uint32_t)block[offset] | ((uint32_t)block[offset + 1] << 8) |
            ((uint32_t)block[offset + 2] << 16) | ((uint32_t)block[offset + 3] << 24);
}

/*! Rewrites the CRC of a block whose payload length is the standard one for its size */
Bytes withCrc(Bytes block) {
    const size_t crcOffset = block.size() - CrcSize;
    const uint32_t crc = crc32(std::span <const uint8_t> (block.data(), crcOffset));
    for (size_t i = 0; i < 4; i++) {
        block[crcOffset + i] = (uint8_t)(crc >> (8 * i));
    }
    return block;
}

Bytes padded(const Bytes &block, size_t size, uint8_t fill = 0xFF) {
    Bytes region(size, fill);
    std::copy(block.begin(), block.end(), region.begin());
    return region;
}

bool contains(const std::string &text, const std::string &part) {
    return text.find(part) != std::string::npos;
}

void checkInvalid(const Bytes &region, PayloadKind kind, const std::string &reason, const std::string &what) {
    const Result r = decode(region, kind);
    check(r.status == Status::Invalid, what + ": status Invalid (got " + toString(r.status) + ")");
    check(contains(r.problem, reason), what + ": problem contains \"" + reason + "\" (got \"" + r.problem + "\")");
}

void checkNotPresent(const Bytes &region, PayloadKind kind, const std::string &what) {
    const Result r = decode(region, kind);
    check(r.status == Status::NotPresent, what + ": status NotPresent (got " + toString(r.status) + ")");
    check(r.problem.empty(), what + ": no problem");
}

void testCrc() {
    const std::string text = "123456789";
    const uint32_t crc = crc32(std::span <const uint8_t> ((const uint8_t *)text.data(), text.size()));
    check(crc == 0xCBF43926u, "crc32(\"123456789\") == 0xCBF43926");
    check(crc32(std::span <const uint8_t> ()) == 0x00000000u, "crc32 of nothing == 0");
    check(crc32(std::span <const uint8_t> (FtdiVector.data(), 26)) == storedCrc(FtdiVector, 26), "crc32 of the FTDI vector matches zlib");
    check(crc32(std::span <const uint8_t> (OkVector.data(), 38)) == storedCrc(OkVector, 38), "crc32 of the Opal Kelly vector matches zlib");
}

void testSizes() {
    check(blockSize(PayloadKind::Ftdi) == 30 && FtdiBlockSize == 30, "FTDI block is 30 bytes");
    check(blockSize(PayloadKind::OpalKelly) == 42 && OpalKellyBlockSize == 42, "Opal Kelly block is 42 bytes");
    check(FtdiVector.size() == 30 && OkVector.size() == 42, "test vectors have the documented sizes");
}

void checkFtdiFields(const Result &r, const std::string &what) {
    check(r.status == Status::Valid, what + ": Valid (problem: " + r.problem + ")");
    const Fields &f = r.fields;
    check(f.layoutVersion == 1, what + ": layout 1");
    check(f.productVersion == 10 && f.productSubversion == 24, what + ": 10/24");
    check(f.fwMajor == 1 && f.fwMinor == 2 && f.fwPatch == 3, what + ": fw 1.2.3");
    check(f.protocol == 5, what + ": protocol 5");
    check(f.ftdi.maintenanceChannel == 1 && f.ftdi.fpgaModel == 4 && f.ftdi.masterFlash == 2 && f.ftdi.hasCalEeprom == 1,
          what + ": hw 1/4/2/1");
    check(f.secondarySerial.empty(), what + ": no serial");
    check(r.problem.empty(), what + ": no problem");
}

void checkOkFields(const Result &r, const std::string &what) {
    check(r.status == Status::Valid, what + ": Valid (problem: " + r.problem + ")");
    const Fields &f = r.fields;
    check(f.productVersion == 15 && f.productSubversion == 3, what + ": 15/3");
    check(f.fwMajor == 7 && f.fwMinor == 1 && f.fwPatch == 2, what + ": fw 7.1.2");
    check(f.protocol == 2, what + ": protocol 2");
    check(f.secondarySerial == "SN-0042", what + ": serial SN-0042 (got \"" + f.secondarySerial + "\")");
}

void testValidVectors() {
    checkFtdiFields(decode(FtdiVector, PayloadKind::Ftdi), "FTDI vector");
    checkFtdiFields(decode(padded(FtdiVector, 46), PayloadKind::Ftdi), "FTDI vector + 0xFF");
    checkOkFields(decode(OkVector, PayloadKind::OpalKelly), "OK vector");
    checkOkFields(decode(padded(OkVector, 0x10000), PayloadKind::OpalKelly), "OK vector + 0xFF up to 64 KiB");

    /*! Serial of 16 characters: no padding at all */
    Bytes full = OkVector;
    const std::string serial = "0123456789ABCDEF";
    std::copy(serial.begin(), serial.end(), full.begin() + 22);
    Result r = decode(withCrc(full), PayloadKind::OpalKelly);
    check(r.status == Status::Valid && r.fields.secondarySerial == serial, "OK serial of 16 characters");

    /*! Empty serial */
    Bytes empty = OkVector;
    std::fill(empty.begin() + 22, empty.begin() + 38, 0x00);
    r = decode(withCrc(empty), PayloadKind::OpalKelly);
    check(r.status == Status::Valid && r.fields.secondarySerial.empty(), "OK empty serial");

    /*! Unknown hardware codes do not invalidate the block */
    Bytes unknownHw = FtdiVector;
    unknownHw[22] = 7;
    unknownHw[23] = 0;
    unknownHw[24] = 200;
    unknownHw[25] = 9;
    r = decode(withCrc(unknownHw), PayloadKind::Ftdi);
    check(r.status == Status::Valid, "FTDI unknown hw codes: Valid");
    check(r.fields.ftdi.maintenanceChannel == 7 && r.fields.ftdi.fpgaModel == 0 &&
          r.fields.ftdi.masterFlash == 200 && r.fields.ftdi.hasCalEeprom == 9, "FTDI unknown hw codes kept");

    /*! The reserved byte is not checked, as in nvmtool */
    Bytes reserved = FtdiVector;
    reserved[9] = 0x5A;
    check(decode(withCrc(reserved), PayloadKind::Ftdi).status == Status::Valid, "FTDI reserved byte ignored");

    /*! u16 values above 0xFF are decoded as they are */
    Bytes big = FtdiVector;
    big[11] = 0x01;     /*!< productVersion 0x010A */
    r = decode(withCrc(big), PayloadKind::Ftdi);
    check(r.status == Status::Valid && r.fields.productVersion == 0x010A, "FTDI productVersion > 0xFF decoded");
}

void testInvalidBlocks() {
    /*! One altered byte: CRC */
    for (size_t i = 10; i < 26; i++) {
        Bytes altered = FtdiVector;
        altered[i] ^= 0x01;
        checkInvalid(altered, PayloadKind::Ftdi, "CRC", "FTDI byte " + std::to_string(i) + " altered");
    }
    Bytes alteredCrc = FtdiVector;
    alteredCrc[29] ^= 0x80;
    checkInvalid(alteredCrc, PayloadKind::Ftdi, "CRC", "FTDI CRC altered");
    Bytes alteredOk = OkVector;
    alteredOk[25] = 'X';
    checkInvalid(alteredOk, PayloadKind::OpalKelly, "CRC", "OK serial altered");

    /*! Layout version 2, with a correct CRC */
    Bytes layout2 = FtdiVector;
    layout2[4] = 2;
    checkInvalid(withCrc(layout2), PayloadKind::Ftdi, "unknown layout version 2", "FTDI layout 2");
    Bytes layout0x0100 = OkVector;
    layout0x0100[4] = 0;
    layout0x0100[5] = 1;
    checkInvalid(withCrc(layout0x0100), PayloadKind::OpalKelly, "unknown layout version 256", "OK layout 0x0100");

    /*! Payload kind of the other device type */
    checkInvalid(FtdiVector, PayloadKind::OpalKelly, "payload kind 1", "FTDI block on an Opal Kelly device");
    checkInvalid(OkVector, PayloadKind::Ftdi, "payload kind 2", "Opal Kelly block on an FTDI device");
    Bytes kind3 = FtdiVector;
    kind3[8] = 3;
    checkInvalid(withCrc(kind3), PayloadKind::Ftdi, "unknown payload kind 3", "payload kind 3");

    /*! Wrong payload length, with a CRC recomputed at the original position */
    Bytes length17 = FtdiVector;
    length17[6] = 17;
    checkInvalid(withCrc(length17), PayloadKind::Ftdi, "payload length 17", "FTDI payload length 17");
    Bytes okLength16 = OkVector;
    okLength16[6] = 16;
    checkInvalid(withCrc(okLength16), PayloadKind::OpalKelly, "payload length 16", "OK payload length 16");

    /*! Serial: a character after the padding, a non printable character */
    Bytes padding = OkVector;
    padding[22 + 9] = 'X';
    checkInvalid(withCrc(padding), PayloadKind::OpalKelly, "padding", "OK character after the padding");
    Bytes padding0xFF = OkVector;
    padding0xFF[37] = 0xFF;
    checkInvalid(withCrc(padding0xFF), PayloadKind::OpalKelly, "padding", "OK 0xFF in the padding");
    Bytes control = OkVector;
    control[22 + 1] = 0x01;
    checkInvalid(withCrc(control), PayloadKind::OpalKelly, "non printable", "OK non printable character");
    Bytes del = OkVector;
    del[22] = 0x7F;
    checkInvalid(withCrc(del), PayloadKind::OpalKelly, "non printable", "OK DEL character");
}

void testShortAndBlankRegions() {
    checkNotPresent(Bytes(), PayloadKind::Ftdi, "empty buffer");
    checkNotPresent(Bytes(FtdiVector.begin(), FtdiVector.begin() + 3), PayloadKind::Ftdi, "3 bytes of magic");
    checkInvalid(Bytes(FtdiVector.begin(), FtdiVector.begin() + 4), PayloadKind::Ftdi, "header", "magic only");
    checkInvalid(Bytes(FtdiVector.begin(), FtdiVector.begin() + 5), PayloadKind::Ftdi, "header", "5 bytes");
    checkInvalid(Bytes(FtdiVector.begin(), FtdiVector.begin() + 29), PayloadKind::Ftdi, "does not fit", "29 bytes (FTDI)");
    checkInvalid(Bytes(OkVector.begin(), OkVector.begin() + 41), PayloadKind::OpalKelly, "does not fit", "41 bytes (OK)");
    checkInvalid(Bytes(OkVector.begin(), OkVector.begin() + 30), PayloadKind::OpalKelly, "does not fit", "30 bytes (OK)");

    /*! Buffer that ends right after the magic: no read past the end (checked by the debug iterators) */
    for (size_t size = 0; size <= FtdiVector.size(); size++) {
        const Result r = decode(Bytes(FtdiVector.begin(), FtdiVector.begin() + size), PayloadKind::Ftdi);
        check((size == FtdiVector.size()) == (r.status == Status::Valid), "FTDI prefix of " + std::to_string(size) + " bytes");
    }
    for (size_t size = 0; size <= OkVector.size(); size++) {
        const Result r = decode(Bytes(OkVector.begin(), OkVector.begin() + size), PayloadKind::OpalKelly);
        check((size == OkVector.size()) == (r.status == Status::Valid), "OK prefix of " + std::to_string(size) + " bytes");
    }

    checkNotPresent(Bytes(46, 0xFF), PayloadKind::Ftdi, "FTDI all 0xFF");
    checkNotPresent(Bytes(46, 0x00), PayloadKind::Ftdi, "FTDI all 0x00");
    checkNotPresent(Bytes(0x10000, 0xFF), PayloadKind::OpalKelly, "OK all 0xFF");
    checkNotPresent(Bytes(0x10000, 0x00), PayloadKind::OpalKelly, "OK all 0x00");

    /*! Legacy Opal Kelly content: six u16 without the magic */
    Bytes legacy(0x10000, 0xFF);
    const uint8_t sixWords[12] = {13, 0, 2, 0, 9, 0, 0, 0, 0, 0, 1, 0};
    std::copy(sixWords, sixWords + 12, legacy.begin());
    checkNotPresent(legacy, PayloadKind::OpalKelly, "OK legacy words");
}

void testFtdiTupleChoice() {
    const Result valid = decode(FtdiVector, PayloadKind::Ftdi);
    Bytes corrupted = FtdiVector;
    corrupted[12] ^= 0x01;
    const Result invalid = decode(corrupted, PayloadKind::Ftdi);
    const Result notPresent = decode(Bytes(46, 0xFF), PayloadKind::Ftdi);

    /*! Valid block with different legacy words (e.g. fw updated by nvmtool, words 0x74 / 0x75 still old): the block wins */
    DeviceTuple_t t = FtdiEeprom56::selectDeviceTuple(valid, true, 0x030C, 0x0082);
    check(t.source == DeviceTupleSourceInfoLayout, "valid block: source InfoLayout");
    check(t.version == (DeviceVersion_t)10 && t.subversion == (DeviceSubversion_t)24, "valid block: 10/24");
    check(t.fwVersion == 1 && t.fwMinor == 2 && t.fwPatch == 3, "valid block: fw 1.2.3");
    t = FtdiEeprom56::selectDeviceTuple(valid, false, 0xFFFF, 0xFFFF);
    check(t.source == DeviceTupleSourceInfoLayout && t.fwVersion == 1, "valid block, legacy words not read");

    /*! Invalid block: legacy words, as before */
    t = FtdiEeprom56::selectDeviceTuple(invalid, true, 0x030C, 0x0082);
    check(t.source == DeviceTupleSourceLegacy, "invalid block: source Legacy");
    check(t.version == DeviceVersionE16 && t.subversion == DeviceSubversionE16eArtix7PCBV01, "invalid block: 3/12 from word 0x74");
    check(t.fwVersion == 0x82 && t.fwMinor == 0 && t.fwPatch == 0, "invalid block: fw 130.0.0 from word 0x75");

    /*! No block: legacy words, as before */
    t = FtdiEeprom56::selectDeviceTuple(notPresent, true, 0x0A13, 0x0001);
    check(t.source == DeviceTupleSourceLegacy && t.version == DeviceVersionE4p &&
          t.subversion == DeviceSubversionEL07CDx8Patch_artix7_PCBV01 && t.fwVersion == 1, "no block: legacy 10/19/1");

    /*! Nothing readable */
    t = FtdiEeprom56::selectDeviceTuple(invalid, false, 0x030C, 0x0082);
    check(t.source == DeviceTupleSourceNone && t.version == DeviceVersionUndefined &&
          t.subversion == DeviceSubversionUndefined && t.fwVersion == 0, "invalid block, legacy not read: undefined");
    t = FtdiEeprom56::selectDeviceTuple(notPresent, false, 0x030C, 0x0082);
    check(t.source == DeviceTupleSourceNone, "no block, legacy not read: undefined");

    /*! Version and subversion above 0xFF become Undefined, they are not truncated */
    Fields f = valid.fields;
    f.productVersion = 0x010A;
    f.productSubversion = 0x0118;
    t = FtdiEeprom56::deviceTupleFromInfo(f);
    check(t.version == DeviceVersionUndefined && t.subversion == DeviceSubversionUndefined, "u16 > 0xFF -> Undefined");
    f.productVersion = 0x00FF;
    f.productSubversion = 0x00FE;
    t = FtdiEeprom56::deviceTupleFromInfo(f);
    check(t.version == DeviceVersionUndefined && t.subversion == (DeviceSubversion_t)0xFE, "0xFF / 0xFE kept");

    /*! operator== compares version, subversion and fw major only */
    DeviceTuple_t table;
    table.version = (DeviceVersion_t)10;
    table.subversion = (DeviceSubversion_t)24;
    table.fwVersion = 1;
    check(FtdiEeprom56::deviceTupleFromInfo(valid.fields) == table, "tuple 1.2.3 equals table entry with major 1");
    table.fwVersion = 2;
    check(FtdiEeprom56::deviceTupleFromInfo(valid.fields) != table, "tuple 1.2.3 differs from table entry with major 2");
}

} // namespace

int main() {
    testCrc();
    testSizes();
    testValidVectors();
    testInvalidBlocks();
    testShortAndBlankRegions();
    testFtdiTupleChoice();
    return ftditest::summary("infolayout_tests");
}
