#ifndef FTDIEEPROM_H
#define FTDIEEPROM_H

#include <string>

#define NOMINMAX
#ifdef _WIN32 /*! _WIN32 isolates both 32 and 64 bit windows systems, _WIN64 isolates only 64 */
#include <windows.h>
#elif __linux__
#include "WinTypes.h"
#include <cstdint>
#else
#endif
#include "ftd2xx.h"

#include "ftdi_utils_global.h"

#define EMF_FTDI_LIB_TEST_FAKE_ID "DEMO_FTDI_LibLoadTest" /*!< Fake device listed with e384_DEMO.pls, tests only the loading of the FTDI libraries */

typedef enum {
    FtdiEepromId56,
    FtdiEepromIdDemo
} FtdiEepromId_t;

typedef enum {
    DeviceVersionE16 = 0x03,
    DeviceVersionE4 = 0x04,
    DeviceVersionTestBoard = 0x06,
    DeviceVersionEpatch = 0x07,
    DeviceVersionENPR = 0x08,
    DeviceVersionE1 = 0x09,
    DeviceVersionE4p = 0x0A,
    DeviceVersionE2 = 0x0C,
    DeviceVersionE8p = 0x10,
    DeviceVersionSuperDuck = 0x11,
    DeviceVersionDemo = 0xFD,
    DeviceVersionPrototype = 0xFE,
    DeviceVersionUndefined = 0xFF
} DeviceVersion_t;

typedef enum {
    /*! Subversions used for ver = 03 */
    DeviceSubversionE16FastPulses = 4,
    DeviceSubversionE16n = 5,
    DeviceSubversionE16e = 8,
    DeviceSubversionE16eth = 9,
    DeviceSubversionE16HC_PCBV00_EL06de = 10,
    DeviceSubversionE16HC_PCBV01_EL06de = 11,
    DeviceSubversionE16eArtix7PCBV01 = 12,
    DeviceSubversionE16e1L = 13,
    DeviceSubversionE16HC_PCBV01_EL06f = 14,
    DeviceSubversionE16HC_PCBV02_EL06f = 15,
    DeviceSubversionE16nEL08a = 16,
    DeviceSubversionE16HC_PCBV02_EL06de = 17,
    DeviceSubversionE16eArtix7PCB_V01_EL08b = 18,

    /*! Subversions used for ver = 04 */
    DeviceSubversionE4n = 3,
    DeviceSubversionE4e = 8,
    DeviceSubversionE4nQc01a = 9,
    DeviceSubversionE4nQc01a_PCBV02 = 10,

    /*! Subversions used for ver = 06 */
    DeviceSubversionTestBoardDlp = 3,
    DeviceSubversionTestBoardEL06b = 5,
    DeviceSubversionTestBoardEL06c = 6,
    DeviceSubversionTestBoardEL06d = 7,
    DeviceSubversionTestBoardEL06e = 8,
    DeviceSubversionTestBoardEL04d = 9,
    DeviceSubversionTestBoardEL04e = 10,
    DeviceSubversionTestBoardEL04f = 11,
    DeviceSubversionTestBoardEL06f = 12,
    DeviceSubversionTestBoardQC01a_PCBV02 = 15,
    DeviceSubversionTestBoardEL09a_PCBV01 = 16,
    DeviceSubversionTestBoardEL08b_PCBV01 = 22,
    DeviceSubversionTestBoardEL10a_PCBV01 = 27,

    /*! Subversions used for ver = 07 */
    DeviceSubversionEl03D = 1,
    DeviceSubversionEl03F_4D_PCBV02 = 2,
    DeviceSubversionEl03F_4E_PCBV02 = 3,
    DeviceSubversionEl04F = 4,
    DeviceSubversionEl03F_4D_PCBV03 = 5,
    DeviceSubversionEl03F_4E_PCBV03 = 6,
    DeviceSubversionEl03F_4F_PCBV03 = 8,
    DeviceSubversionEl03F_4F_PCBV01_AnalogOut = 9,
    DeviceSubversionEl03F_4F_PCBV02 = 10,
    DeviceSubversionEl03F_4F_PCBV03b = 11,
    DeviceSubversionEl04F2_DacExt = 12,
    DeviceSubversionEl03F_4D_PCBV03b = 13,
    DeviceSubversionEl03F_4D_PCBV05 = 14,

    /*! Subversions used for ver = 08 */
    DeviceSubversionENPR = 2,
    DeviceSubversionENPRHC = 8,
    DeviceSubversionE2QcDebug = 10,
    DeviceSubversionE2QcDebugIntVcm = 11,
    DeviceSubversionENPRHcEL06g = 12,

    /*! Subversions used for ver = 09 */
    DeviceSubversionE1bEL03C_PCBV02 = 1,
    DeviceSubversionE1bEL03C = 2,
    DeviceSubversionE1LightEL03C = 4,
    DeviceSubversionE1PlusEL03C = 5,
    DeviceSubversionE1HcEL03C = 6,
    DeviceSubversionE1LightEL03F = 7,
    DeviceSubversionE1PlusEL03F = 8,
    DeviceSubversionE1HcEL03F = 9,
    DeviceSubversionE1ULN = 10,
    DeviceSubversionE1LightGen2EL03cPCBV01 = 11,
    DeviceSubversionE1PlusGen2EL03cPCBV01 = 12,
    DeviceSubversionE1ULNGen2EL03cPCBV06 = 13,
    DeviceSubversionE1HcGen2EL09aPCBV01 = 14,
    DeviceSubversionE1LightEL03FXC3S500E = 15,
    DeviceSubversionE1LightGen2EL03cPCBULNGen2V067 = 16,

    /*! Subversions used for ver = 0A */
    DeviceSubversionEL04Fx4 = 1,
    DeviceSubversionEL04Fx4Patch = 2,
    DeviceSubversionEL04Fx8Patch = 3,
    DeviceSubversionEL07ABx4Patch = 5,
    DeviceSubversionEL07ABx8Patch = 6,
    DeviceSubversionEL07ABx8Patch_artix7_PCBV00_1 = 8,
    DeviceSubversionEL07ABx8Patch_artix7_PCBV00_2 = 10,
    DeviceSubversionEL07CDx8Patch_artix7_PCBV00_1 = 12,
    DeviceSubversionEL07CDx8Patch_artix7_PCBV00_2 = 14,
    DeviceSubversionEL07CDx4Patch_artix7_PCBV00_1 = 16,
    DeviceSubversionEL07CDx4Patch_artix7_PCBV00_2 = 17,
    DeviceSubversionEL07CDx4Patch_artix7_PCBV01 = 18,
    DeviceSubversionEL07CDx8Patch_artix7_PCBV01 = 19,
    DeviceSubversionEL07CDx4Patch_artix7_PCBV02 = 21,
    DeviceSubversionEL07CDx8Patch_artix7_PCBV02 = 22,
    DeviceSubversionEL07Ex8Patch_artix7_PCBV03 = 24,

    /*! Subversions used for ver = 0C */
    DeviceSubversionE2HC = 1,
    DeviceSubversionE2HC_EL06g = 2,

    /*! Subversions used for ver = 10 */
    DeviceSubversionE8nPatch_artix7_PCBV01 = 1,
    DeviceSubversionE8nPatch_artix7_EL07c_PCBV02 = 2,
    DeviceSubversionE8nPatch_artix7_EL07e_PCBV02 = 3,

    /*! Subversions used for ver = 11 */
    DeviceSubversionSuperDuckPcbV01 = 1,
    DeviceSubversionSuperDuckPcbV02 = 2,

    /*! Subversions used for ver = FD */
    DeviceSubversionEPatchDemo = 1,
    DeviceSubversionE8PatchDemo = 2,
    DeviceSubversionEnprDemo = 3,
    DeviceSubversionFakeFtdi = 4,

    /*! Subversions used for ver = FE */
    DeviceSubversionProtoE1E4nBased = 1,
    DeviceSubversionProtoE16HcCdb = 4,
    DeviceSubversionProtoEl04E = 9,
    DeviceSubversionProtoEl03F_4E = 10,
    DeviceSubversionProtoE2HCExtAdc = 14,
    DeviceSubversionProtoE2HCIntAdc = 15,
    DeviceSubversionProtoENPRFairyLight = 16,
    DeviceSubversionProtoENPR2Channels = 17,
    DeviceSubversionProtoOrbitMiniSineWave = 18,
    DeviceSubversionProtoE16nSineWave = 19,
    DeviceSubversionProtoENPRNanopipette = 20,
    DeviceSubversionProtoProtoE1ULN = 21,
    DeviceSubversionProtoE4TtlPulseTrain = 22,
    DeviceSubversionProtoProtoE1ULNSplitted = 23,
    DeviceSubversionProtoE2Uln = 24,
    DeviceSubversionProtoE16nRamps = 27,
    DeviceSubversionProtoE4nTriggerIn = 28,


    /*! Subversions used for ver = 0xFF */
    DeviceSubversionUndefined = 0xFF
} DeviceSubversion_t ;

/*! \brief Where the values of a DeviceTuple_t come from. */
typedef enum {
    DeviceTupleSourceNone,          /*!< Nothing could be read (or fixed values of a demo device) */
    DeviceTupleSourceInfoLayout,    /*!< "ELNF" info block, layout 1, in the EEPROM user area (see infolayout.h) */
    DeviceTupleSourceLegacy         /*!< Legacy EEPROM words 0x74 / 0x75 */
} DeviceTupleSource_t;

typedef struct DeviceTuple {
    DeviceVersion_t version = DeviceVersionUndefined;
    DeviceSubversion_t subversion = DeviceSubversionUndefined;
    uint32_t fwVersion = 0;     /*!< Fw major version */
    /*! Added in ftdi_utils 1.10.0, at the end of the struct to keep the code that initializes it compiling */
    uint32_t fwMinor = 0;       /*!< 0 when read from the legacy words, that store only the major */
    uint32_t fwPatch = 0;       /*!< 0 when read from the legacy words, that store only the major */
    DeviceTupleSource_t source = DeviceTupleSourceNone;
} DeviceTuple_t;

/*! \brief Compares version, subversion and fw major only.
 *  fwMinor, fwPatch and source are deliberately ignored: the device type tables (deviceTupleMapping in
 *  the communication libraries) contain the major only, so a tuple read from the new info layout with
 *  minor != 0 must still match the table entry of its major. */
inline bool operator == (const DeviceTuple_t &a, const DeviceTuple_t &b) {
    return ((a.version == b.version) && (a.subversion == b.subversion) && (a.fwVersion == b.fwVersion));
}

inline bool operator != (const DeviceTuple_t &a, const DeviceTuple_t &b) {
    return !(a == b);
}


class FTDIUTILSSHARED_EXPORT FtdiEeprom {
public:
    FtdiEeprom(std::string deviceId);
    virtual ~FtdiEeprom();

    static FtdiEepromId_t getFtdiEepromId(std::string deviceId);
    virtual bool openConnection(char channel = 'A');
    virtual bool closeConnection();
    DeviceTuple_t getDeviceTuple();
    /*! \brief Why the "ELNF" info block was rejected when its magic was present (empty otherwise).
     *  The tuple then comes from the legacy words, if they could be read. */
    std::string getInfoLayoutProblem();
    uint16_t getVcOffset();
    bool readEepromWord(DWORD address, LPWORD result);

protected:
    std::string deviceId;
    char communicationChannel;
    std::string communicationSerial;
    DeviceTuple_t deviceTuple;
    std::string infoLayoutProblem;
    uint16_t vcOffset = 0;
    bool connectionOpened = false;
    FT_HANDLE handler;

    virtual bool loadData() = 0;
    virtual bool loadDeviceTuple() = 0;
    virtual bool loadVcOffset() = 0;
};

#endif // FTDIEEPROM_H
