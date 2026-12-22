#include <ptlib.h>
#include <ptlib/sound.h>

#define ALSA_PCM_NEW_HW_PARAMS_API 1
#include <alsa/asoundlib.h>


class PSoundChannelALSA : public PSoundChannel {
 public:
  PSoundChannelALSA();
  ~PSoundChannelALSA();
  static PStringArray GetDeviceNames(PSoundChannel::Directions);
  static PString GetDefaultDevice(PSoundChannel::Directions);
  bool Open(const Params & params) override;
  PString GetName() const override { return device; }
  PBoolean Close() override;
  PBoolean Write(const void * buf, PINDEX len) override;
  PBoolean Read(void * buf, PINDEX len) override;
  PBoolean SetFormat(unsigned numChannels, unsigned sampleRate, unsigned bitsPerSample) override;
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
  PBoolean SetVolume(unsigned);
  PBoolean GetVolume(unsigned &) override;
  PBoolean IsOpen() const override;

 private:
  static void UpdateDictionary(PSoundChannel::Directions);
  bool SetHardwareParams();
  PBoolean Volume(PBoolean, unsigned, unsigned &);

  PString device;
  unsigned mNumChannels;
  unsigned mSampleRate;
  unsigned mBitsPerSample;
  PBoolean isInitialised;

  snd_pcm_t *pcm_handle; /* Handle, different from the PChannel handle */
  int card_nr;

  PMutex device_mutex;

  PINDEX m_bufferSize;
  PINDEX m_bufferCount;

  /** Number of bytes in a ALSA frame. a frame may only be 4ms long*/
  int frameBytes; 
};
