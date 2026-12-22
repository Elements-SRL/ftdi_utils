#include "ftdieeprom56.h"

#include <algorithm>
#include <array>

#include "ftd2xxwrapper.h"

FtdiEeprom56::FtdiEeprom56(std::string deviceId) :
    FtdiEeprom(deviceId) {

    this->loadData();
}

FtdiEeprom56::~FtdiEeprom56() {

}

DeviceTuple_t FtdiEeprom56::selectDeviceTuple(const InfoLayout::Result &info, bool legacyRead, WORD versionSubversionWord, WORD firmwareWord) {
    if (info.status == InfoLayout::Status::Valid) {
        return deviceTupleFromInfo(info.fields);
    }
    if (legacyRead) {
        return deviceTupleFromLegacyWords(versionSubversionWord, firmwareWord);
    }
    return DeviceTuple_t();
}

DeviceTuple_t FtdiEeprom56::deviceTupleFromInfo(const InfoLayout::Fields &fields) {
    DeviceTuple_t tuple;
    tuple.version = (fields.productVersion > 0xFF ? DeviceVersionUndefined : (DeviceVersion_t)fields.productVersion);
    tuple.subversion = (fields.productSubversion > 0xFF ? DeviceSubversionUndefined : (DeviceSubversion_t)fields.productSubversion);
    tuple.fwVersion = fields.fwMajor;
    tuple.fwMinor = fields.fwMinor;
    tuple.fwPatch = fields.fwPatch;
    tuple.source = DeviceTupleSourceInfoLayout;
    return tuple;
}

DeviceTuple_t FtdiEeprom56::deviceTupleFromLegacyWords(WORD versionSubversionWord, WORD firmwareWord) {
    DeviceTuple_t tuple;
    tuple.version = (DeviceVersion_t)((versionSubversionWord >> 8) & 0xFF);
    tuple.subversion = (DeviceSubversion_t)(versionSubversionWord & 0xFF);
    tuple.fwVersion = firmwareWord;
    tuple.source = DeviceTupleSourceLegacy;
    return tuple;
}

bool FtdiEeprom56::loadData() {
    if (!this->openConnection()) {
        return false;
    }

    /*! The connection is closed on every path: an open handle would keep the channel busy */
    bool ok = this->loadDeviceTuple() && this->loadVcOffset();

    if (!this->closeConnection()) {
        return false;
    }

    return ok;
}

InfoLayout::Result FtdiEeprom56::readInfoLayout() {
    /*! FT_EE_UASize and FT_EE_UARead are optional in the FTD2XX library: FT_NOT_SUPPORTED, like any
     *  other failure, means "no block" and leads to the legacy words */
    DWORD userAreaSize = 0;
    if (Ftd2xxWrapper::FTW_EE_UASize(handler, &userAreaSize) != FT_OK || userAreaSize < InfoLayout::FtdiBlockSize) {
        return InfoLayout::Result();
    }

    /*! Only the block is needed: the bytes after it are ignored by the decoder */
    std::array <uint8_t, InfoLayout::FtdiBlockSize> buffer;
    buffer.fill(0xFF);
    DWORD bytesRead = 0;
    if (Ftd2xxWrapper::FTW_EE_UARead(handler, buffer.data(), (DWORD)buffer.size(), &bytesRead) != FT_OK) {
        return InfoLayout::Result();
    }
    const size_t validBytes = (std::min)((size_t)bytesRead, buffer.size());
    return InfoLayout::decode(std::span <const uint8_t> (buffer.data(), validBytes), InfoLayout::PayloadKind::Ftdi);
}

bool FtdiEeprom56::loadDeviceTuple() {
    const InfoLayout::Result info = this->readInfoLayout();
    infoLayoutProblem = info.problem;

    WORD versionSubversion = 0xFFFF;
    WORD firmware = 0xFFFF;
    bool legacyRead = false;
    if (info.status != InfoLayout::Status::Valid) {
        legacyRead = this->readEepromWord(E56_DEVICE_VER_ADDR, &versionSubversion) &&
                this->readEepromWord(E56_FW_VER_ADDR, &firmware);
    }

    deviceTuple = selectDeviceTuple(info, legacyRead, versionSubversion, firmware);
    return deviceTuple.source != DeviceTupleSourceNone;
}

bool FtdiEeprom56::loadVcOffset() {
    return this->readEepromWord(E56_VC_OFFSET_ADDR, &vcOffset);
}
