#ifndef __ZED_ONE_CONTROLLER_H__
#define __ZED_ONE_CONTROLLER_H__

#include <map>
#include <mutex>
#include <vector>

#include <sl/CameraOne.hpp>

#include "sl/c_api/types_c.h"

class ZEDOneController {
public:
    // Creates the instance on first use; nullptr for an id outside [0, MAX_CAMERA_PLUGIN).
    static ZEDOneController* get(int id);
    // nullptr unless the instance exists and its camera is opened.
    static ZEDOneController* getOpened(int id);
    static bool isNotCreated(int id);
    static void destroyInstance(int id);

    void close();

    int initFromLive(SL_InitParametersOne* params, unsigned int serial_number, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);
    int initFromSVO(SL_InitParametersOne* params, const char* path_svo, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);
    int initFromStream(SL_InitParametersOne* params, const char* ip, int port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);
    int initFromBus(SL_InitParametersOne* params, unsigned int serial_number, int bus_port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path, sl::BUS_TYPE bus_type);

    sl::ERROR_CODE grab();
    sl::ERROR_CODE setSVOPosition(int position);

    SL_InitParametersOne* getInitParameters();
    SL_CameraOneInformation* getCameraInformation(int width, int height);
    SL_CameraParameters* getCalibrationParameters(bool raw);
    SL_SensorsConfiguration* getSensorsConfiguration();

    sl::ERROR_CODE getSensorsData(SL_SensorsData* data, sl::TIME_REFERENCE time_reference);
    sl::ERROR_CODE getSensorsDataBatchCount(int* count);
    sl::ERROR_CODE getSensorsDataBatch(SL_SensorsData** data);

    sl::ERROR_CODE enableRecording(const SL_RecordingParameters* params);
    void disableRecording();
    SL_RecordingStatus* getRecordingStatus();

    sl::ERROR_CODE ingestDataIntoSVO(const SL_SVOData* data);
    int getSVODataSize(const char* key, unsigned long long ts_begin, unsigned long long ts_end);
    sl::ERROR_CODE retrieveSVOData(int nb_data, SL_SVOData** data);
    int getSVODataKeysSize();
    void getSVODataKeys(int nb_keys, char** keys);

    sl::ERROR_CODE enableStreaming(sl::STREAMING_CODEC codec, unsigned int bitrate, unsigned short port, int gop_size, bool adaptative_bitrate, int chunk_size, int target_framerate);
    SL_StreamingParameters* getStreamingParameters();
    sl::ERROR_CODE retrieveEncodedStreamPacket(sl::ENCODED_STREAM_SOURCE source, SL_EncodedStreamPacket* out_packet);
    void getEncodedStreamsInfo(SL_EncodedStreamInfo out_infos[SL_ENCODED_STREAM_SOURCE_COUNT]);

    sl::CameraOne zed;

private:
    ZEDOneController() = default;
    ~ZEDOneController();
    ZEDOneController(const ZEDOneController&) = delete;
    ZEDOneController& operator=(const ZEDOneController&) = delete;

    void prepare(const SL_InitParametersOne* params, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);
    int open();

    sl::InitParametersOne init_params;
    // sl::InputType does not report the id it was set from, so getInitParameters() reads it back from here.
    int camera_device_id = 0;

    // Serializes grab() against calls that reconfigure the capture (recording, streaming, SVO seek).
    std::mutex sdk_mutex;

    // Staging for the two-step count-then-fetch C functions.
    std::vector<sl::SensorsData> sensors_data_batch;
    bool is_sensors_batch_ready = false;
    std::map<sl::Timestamp, sl::SVOData> svo_data;
    bool is_svo_data_ready = false;

    static ZEDOneController* instance[MAX_CAMERA_PLUGIN];
};

#endif
