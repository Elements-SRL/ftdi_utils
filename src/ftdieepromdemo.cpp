#include "ftdieepromdemo.h"

FtdiEepromDemo::FtdiEepromDemo(std::string deviceId) :
    FtdiEeprom(deviceId) {

    this->loadData();
}

FtdiEepromDemo::~FtdiEepromDemo() {

}

bool FtdiEepromDemo::openConnection(char channel) {
    /*! Appends the channel to the serial */
    communicationSerial = deviceId+channel;

    /*! Fake connection */
    connectionOpened = true;
    return connectionOpened;
}

bool FtdiEepromDemo::closeConnection() {
    /*! Fake disconnection */
    connectionOpened = false;
    return !connectionOpened;
}

bool FtdiEepromDemo::loadData() {
    this->openConnection();
    this->loadDeviceTuple();
    this->closeConnection();

    return true;
}

bool FtdiEepromDemo::loadDeviceTuple() {
    /*! No EEPROM to read */
    if (deviceId == "ePatch Demo") {
        deviceTuple.version = DeviceVersionDemo;
        deviceTuple.subversion = DeviceSubversionEPatchDemo;
        deviceTuple.fwVersion = 129;
    }
    else if (deviceId == "eP8 Demo") {
        deviceTuple.version = DeviceVersionDemo;
        deviceTuple.subversion = DeviceSubversionE8PatchDemo;
        deviceTuple.fwVersion = 129;
    }
    else if (deviceId == "eNPR Demo") {
        deviceTuple.version = DeviceVersionDemo;
        deviceTuple.subversion = DeviceSubversionEnprDemo;
        deviceTuple.fwVersion = 129;
    }
    else if (deviceId == EMF_FTDI_LIB_TEST_FAKE_ID) {
        deviceTuple.version = DeviceVersionDemo;
        deviceTuple.subversion = DeviceSubversionFakeFtdi;
        deviceTuple.fwVersion = 1;
    }
    else {
        deviceTuple.version = DeviceVersionDemo;
        deviceTuple.subversion = DeviceSubversionEnprDemo;
        deviceTuple.fwVersion = 129;
    }

    return true;
}

bool FtdiEepromDemo::loadVcOffset() {
    vcOffset = 1650.0;

    return true;
}
