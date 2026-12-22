#ifndef FTDIEEPROM56_H
#define FTDIEEPROM56_H

#include "ftdieeprom.h"
#include "infolayout.h"

#define E56_DEVICE_VER_ADDR 0x074
#define E56_FW_VER_ADDR 0x0075
#define E56_VC_OFFSET_ADDR 0x07B

/*! \brief 93LC56 EEPROM of the FTDI devices.
 *
 *  The device tuple is read in this order:
 *  1. the "ELNF" info block (layout 1, payloadKind 1) at offset 0 of the EEPROM user area,
 *     written by nvmtool (see infolayout.h);
 *  2. if the block is missing or not valid for any reason (no magic, user area too small or not
 *     readable, FT_NOT_SUPPORTED, CRC, layout version, payload kind or length): the legacy words
 *     0x74 = (version << 8) | subversion and 0x75 = fw major, as before. */
class FTDIUTILSSHARED_EXPORT FtdiEeprom56 : public FtdiEeprom {
public:
    FtdiEeprom56(std::string deviceId);
    ~FtdiEeprom56();

    /*! \brief Chooses the tuple between the info block and the legacy words (pure, no device needed).
     *  \param info Result of InfoLayout::decode() on the user area.
     *  \param legacyRead True if the words 0x74 and 0x75 were read.
     *  \return The tuple of the block if it is valid, otherwise the tuple of the legacy words if they
     *  were read, otherwise an undefined tuple with source DeviceTupleSourceNone. */
    static DeviceTuple_t selectDeviceTuple(const InfoLayout::Result &info, bool legacyRead, WORD versionSubversionWord, WORD firmwareWord);

    /*! \brief Tuple of a valid info block. Version and subversion are u16 in the block, while the enums
     *  stop at 0xFF: a value greater than 0xFF becomes Undefined instead of being truncated. */
    static DeviceTuple_t deviceTupleFromInfo(const InfoLayout::Fields &fields);

    /*! \brief Tuple of the legacy words 0x74 / 0x75 (fwMinor and fwPatch are 0). */
    static DeviceTuple_t deviceTupleFromLegacyWords(WORD versionSubversionWord, WORD firmwareWord);

protected:
    /*! FtdiEeprom interface */
    bool loadData() override;
    bool loadDeviceTuple() override;
    bool loadVcOffset() override;

private:
    InfoLayout::Result readInfoLayout();
};

#endif // FTDIEEPROM56_H
