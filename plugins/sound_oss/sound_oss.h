
#include <ptlib.h>
#include <ptlib/sound.h>
#include <ptlib/socket.h>

//#if !P_USE_INLINES
//#include <ptlib/contain.inl>
//#endif

#if defined(P_LINUX) || defined(P_FREEBSD)
#include <sys/soundcard.h>
#endif

#if defined(P_OPENBSD) || defined(P_NETBSD)
#include <soundcard.h>
#endif

class SoundHandleEntry : public PObject {

  PCLASSINFO(SoundHandleEntry, PObject)

  public:
    SoundHandleEntry();

    int handle;
    int direction;

    unsigned numChannels;
    unsigned sampleRate;
    unsigned bitsPerSample;
    unsigned fragmentValue;
    PBoolean isInitialised;
    unsigned resampleRate;
};

class PSoundChannelOSS: public PSoundChannel
{
 public:
    PSoundChannelOSS();
    ~PSoundChannelOSS();
    static PStringArray GetDeviceNames(PSoundChannel::Directions = Player);
    static PString GetDefaultDevice(PSoundChannel::Directions);
    bool Open(const Params & params) override;
    PBoolean Setup();
    PBoolean Close() override;
    PBoolean IsOpen() const override;
    PBoolean Write(const void * buf, PINDEX len) override;
    PBoolean Read(void * buf, PINDEX len) override;
    PBoolean SetFormat(unsigned numChannels,
                   unsigned sampleRate,
                   unsigned bitsPerSample) override;
    unsigned GetChannels() const override;
    unsigned GetSampleRate() const override;
    unsigned GetSampleSize() const override;
    PBoolean SetBuffers(PINDEX size, PINDEX count) override;
    PBoolean GetBuffers(PINDEX & size, PINDEX & count) override;
    PBoolean HasPlayCompleted() override;
    PBoolean WaitForPlayCompletion() override;
    PBoolean StartRecording() override;
    PBoolean IsRecordBufferFull() override;
    PBoolean AreAllRecordBuffersFull() override;
    PBoolean WaitForRecordBufferFull() override;
    PBoolean WaitForAllRecordBuffersFull() override;
    PBoolean Abort() override;
    PBoolean SetVolume(unsigned newVal);
    PBoolean GetVolume(unsigned &devVol) override;

  protected:
    unsigned mNumChannels;
    unsigned mSampleRate;
    unsigned mBitsPerSample;
    unsigned actualSampleRate;
    PString device;
    PBoolean isInitialised;
    unsigned resampleRate;
};
