#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include <sl/CameraOne.hpp>

#include "sl/c_api/ZEDOneController.hpp"
#include "sl/c_api/zed_one_interface.h"

namespace {

const int NOT_INITIALIZED = static_cast<int>(sl::ERROR_CODE::CAMERA_NOT_INITIALIZED);
const int INVALID_PARAMETERS = static_cast<int>(sl::ERROR_CODE::INVALID_FUNCTION_PARAMETERS);

}  // namespace

#ifdef __cplusplus
extern "C" {
#endif

    /*
    Utils / lifecycle
    */

    INTERFACE_API void sl_one_unload_all_instances(void) {
        for (int i = 0; i < MAX_CAMERA_PLUGIN; i++)
            ZEDOneController::destroyInstance(i);
    }

    INTERFACE_API void sl_one_unload_instance(int camera_id) {
        ZEDOneController::destroyInstance(camera_id);
    }

    INTERFACE_API bool sl_one_create_camera(int camera_id) {
        if (camera_id < 0 || camera_id >= MAX_CAMERA_PLUGIN || !ZEDOneController::isNotCreated(camera_id))
            return false;
        return ZEDOneController::get(camera_id) != nullptr;
    }

    INTERFACE_API void* sl_one_get_camera_handle(int camera_id) {
        if (ZEDOneController::isNotCreated(camera_id)) return nullptr;
        return ZEDOneController::get(camera_id);
    }

    INTERFACE_API int sl_one_open_camera(int camera_id, struct SL_InitParametersOne* init_parameters, const unsigned int serial_number, const char* path_svo, const char* ip,
        int stream_port, int bus_port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
        ZEDOneController* c = ZEDOneController::get(camera_id);
        if (!c) return INVALID_PARAMETERS;

        const SL_INPUT_TYPE input_type = init_parameters ? init_parameters->input_type : SL_INPUT_TYPE_USB;
        switch (input_type) {
        case SL_INPUT_TYPE_SVO:
            return c->initFromSVO(init_parameters, path_svo, output_file, opt_settings_path, opencv_calib_path);
        case SL_INPUT_TYPE_STREAM:
            return c->initFromStream(init_parameters, ip, stream_port, output_file, opt_settings_path, opencv_calib_path);
        case SL_INPUT_TYPE_GMSL:
            return c->initFromBus(init_parameters, serial_number, bus_port, output_file, opt_settings_path, opencv_calib_path, sl::BUS_TYPE::GMSL);
        case SL_INPUT_TYPE_MIPI:
            return c->initFromBus(init_parameters, serial_number, bus_port, output_file, opt_settings_path, opencv_calib_path, sl::BUS_TYPE::MIPI);
        case SL_INPUT_TYPE_HOLOSCAN:
            return c->initFromBus(init_parameters, serial_number, bus_port, output_file, opt_settings_path, opencv_calib_path, sl::BUS_TYPE::HOLOSCAN);
        default:
            return c->initFromLive(init_parameters, serial_number, output_file, opt_settings_path, opencv_calib_path);
        }
    }

    INTERFACE_API int sl_one_open_camera_from_camera_id(int camera_id, struct SL_InitParametersOne* init_parameters, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
        ZEDOneController* c = ZEDOneController::get(camera_id);
        if (!c) return INVALID_PARAMETERS;
        return c->initFromLive(init_parameters, 0, output_file, opt_settings_path, opencv_calib_path);
    }

    INTERFACE_API int sl_one_open_camera_from_serial_number(int camera_id, struct SL_InitParametersOne* init_parameters, const unsigned int serial_number, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
        ZEDOneController* c = ZEDOneController::get(camera_id);
        if (!c) return INVALID_PARAMETERS;
        return c->initFromLive(init_parameters, serial_number, output_file, opt_settings_path, opencv_calib_path);
    }

    INTERFACE_API int sl_one_open_camera_from_svo_file(int camera_id, struct SL_InitParametersOne* init_parameters, const char* path_svo, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
        ZEDOneController* c = ZEDOneController::get(camera_id);
        if (!c) return INVALID_PARAMETERS;
        return c->initFromSVO(init_parameters, path_svo, output_file, opt_settings_path, opencv_calib_path);
    }

    INTERFACE_API int sl_one_open_camera_from_stream(int camera_id, struct SL_InitParametersOne* init_parameters, const char* ip, int stream_port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
        ZEDOneController* c = ZEDOneController::get(camera_id);
        if (!c) return INVALID_PARAMETERS;
        return c->initFromStream(init_parameters, ip, stream_port, output_file, opt_settings_path, opencv_calib_path);
    }

    INTERFACE_API bool sl_one_is_opened(int camera_id) {
        return ZEDOneController::getOpened(camera_id) != nullptr;
    }

    INTERFACE_API void sl_one_close_camera(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (c) c->close();
    }

    INTERFACE_API struct SL_InitParametersOne* sl_one_get_init_parameters(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getInitParameters() : nullptr;
    }

    INTERFACE_API void sl_one_get_device_list(struct SL_DeviceProperties device_list[MAX_CAMERA_PLUGIN], int* nb_devices) {
        const std::vector<sl::DeviceProperties> devices = sl::CameraOne::getDeviceList();
        const int count = std::min(static_cast<int>(devices.size()), MAX_CAMERA_PLUGIN);
        if (nb_devices) *nb_devices = device_list ? count : 0;
        if (!device_list) return;

        for (int i = 0; i < count; i++) {
            const sl::DeviceProperties& in = devices[i];
            SL_DeviceProperties& out = device_list[i];
            memset(&out, 0, sizeof(out));
            out.camera_state = static_cast<SL_CAMERA_STATE>(in.camera_state);
            out.id = in.id;
            strncpy(out.path, in.path.c_str(), sizeof(out.path) - 1);
            strncpy(out.video_device, in.video_device.c_str(), sizeof(out.video_device) - 1);
            out.i2c_port = in.i2c_port;
            out.camera_model = static_cast<SL_MODEL>(in.camera_model);
            out.sn = in.serial_number;
            out.gmsl_port = in.gmsl_port;
            memcpy(out.identifier, in.identifier, sizeof(out.identifier));
            strncpy(out.camera_badge, in.camera_badge.c_str(), sizeof(out.camera_badge) - 1);
            strncpy(out.camera_sensor_model, in.camera_sensor_model.c_str(), sizeof(out.camera_sensor_model) - 1);
            strncpy(out.camera_name, in.camera_name.c_str(), sizeof(out.camera_name) - 1);
            out.input_type = static_cast<SL_INPUT_TYPE>(in.input_type);
            out.sensor_address_left = in.sensor_address_left;
            out.sensor_address_right = in.sensor_address_right;
        }
    }

    INTERFACE_API void sl_one_get_streaming_device_list(struct SL_StreamingProperties streaming_device_list[MAX_CAMERA_PLUGIN], int* nb_devices) {
        const std::vector<sl::StreamingProperties> devices = sl::CameraOne::getStreamingDeviceList();
        const int count = std::min(static_cast<int>(devices.size()), MAX_CAMERA_PLUGIN);
        if (nb_devices) *nb_devices = streaming_device_list ? count : 0;
        if (!streaming_device_list) return;

        for (int i = 0; i < count; i++) {
            const sl::StreamingProperties& in = devices[i];
            SL_StreamingProperties& out = streaming_device_list[i];
            memset(&out, 0, sizeof(out));
            strncpy(reinterpret_cast<char*>(out.ip), in.ip.c_str(), sizeof(out.ip) - 1);
            out.port = in.port;
            out.serial_number = in.serial_number;
            out.current_bitrate = in.current_bitrate;
            out.codec = static_cast<SL_STREAMING_CODEC>(in.codec);
            out.camera_model = static_cast<SL_MODEL>(in.camera_model);
        }
    }

    INTERFACE_API int sl_one_reboot(void) {
        return static_cast<int>(sl::CameraOne::reboot());
    }

    /*
    Grab / images
    */

    INTERFACE_API int sl_one_grab(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->grab()) : NOT_INITIALIZED;
    }

    INTERFACE_API int sl_one_read(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.read()) : NOT_INITIALIZED;
    }

    INTERFACE_API int sl_one_retrieve_image(int camera_id, void* image_ptr, enum SL_VIEW type, enum SL_MEM mem, int width, int height) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!image_ptr) return INVALID_PARAMETERS;
        if (type == SL_VIEW_LEFT_NV12_UNRECTIFIED || type == SL_VIEW_RIGHT_NV12_UNRECTIFIED) return INVALID_PARAMETERS;
        // SL_MEM counts from 0 while sl::MEM is a bit flag starting at 1.
        return static_cast<int>(c->zed.retrieveImage(*static_cast<sl::Mat*>(image_ptr), static_cast<sl::VIEW>(type),
            static_cast<sl::MEM>(mem + 1), sl::Resolution(std::max(width, 0), std::max(height, 0))));
    }

    /*
    Camera information
    */

    INTERFACE_API struct SL_CameraOneInformation* sl_one_get_camera_information(int camera_id, int res_width, int res_height) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getCameraInformation(res_width, res_height) : nullptr;
    }

    INTERFACE_API struct SL_CameraParameters* sl_one_get_calibration_parameters(int camera_id, bool raw_params) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getCalibrationParameters(raw_params) : nullptr;
    }

    INTERFACE_API struct SL_SensorsConfiguration* sl_one_get_sensors_configuration(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getSensorsConfiguration() : nullptr;
    }

    INTERFACE_API void sl_one_get_camera_imu_transform(int camera_id, struct SL_Vector3* translation, struct SL_Quaternion* rotation) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return;
        const sl::Transform t = c->zed.getCameraInformation().sensors_configuration.camera_imu_transform;
        if (translation) {
            const sl::Translation trans = t.getTranslation();
            translation->x = trans.x;
            translation->y = trans.y;
            translation->z = trans.z;
        }
        if (rotation) {
            const sl::Orientation orientation = t.getOrientation();
            rotation->x = orientation.x;
            rotation->y = orientation.y;
            rotation->z = orientation.z;
            rotation->w = orientation.w;
        }
    }

    INTERFACE_API int sl_one_get_input_type(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.getCameraInformation().input_type) : -1;
    }

    INTERFACE_API int sl_one_get_zed_serial(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.getCameraInformation().serial_number) : -1;
    }

    INTERFACE_API int sl_one_get_camera_firmware(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.getCameraInformation().camera_configuration.firmware_version) : -1;
    }

    INTERFACE_API int sl_one_get_sensors_firmware(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.getCameraInformation().sensors_configuration.firmware_version) : -1;
    }

    INTERFACE_API int sl_one_get_camera_model(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return static_cast<int>(c ? c->zed.getCameraInformation().camera_model : sl::MODEL::LAST);
    }

    INTERFACE_API float sl_one_get_camera_fps(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getCameraInformation().camera_configuration.fps : -1.f;
    }

    INTERFACE_API int sl_one_get_width(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.getCameraInformation().camera_configuration.resolution.width) : -1;
    }

    INTERFACE_API int sl_one_get_height(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? static_cast<int>(c->zed.getCameraInformation().camera_configuration.resolution.height) : -1;
    }

    /*
    Sensors
    */

    INTERFACE_API int sl_one_get_sensors_data(int camera_id, struct SL_SensorsData* data, enum SL_TIME_REFERENCE time_reference) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!data) return INVALID_PARAMETERS;
        return static_cast<int>(c->getSensorsData(data, static_cast<sl::TIME_REFERENCE>(time_reference)));
    }

    INTERFACE_API int sl_one_get_sensors_data_batch_count(int camera_id, int* count) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!count) return INVALID_PARAMETERS;
        return static_cast<int>(c->getSensorsDataBatchCount(count));
    }

    INTERFACE_API int sl_one_get_sensors_data_batch(int camera_id, struct SL_SensorsData** data) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!data) return INVALID_PARAMETERS;
        return static_cast<int>(c->getSensorsDataBatch(data));
    }

    INTERFACE_API int sl_one_get_imu_orientation(int camera_id, struct SL_Quaternion* quat, enum SL_TIME_REFERENCE time_reference) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!quat) return INVALID_PARAMETERS;
        sl::SensorsData sensors_data;
        const sl::ERROR_CODE err = c->zed.getSensorsData(sensors_data, static_cast<sl::TIME_REFERENCE>(time_reference));
        const sl::Orientation orientation = sensors_data.imu.pose.getOrientation();
        quat->x = orientation.x;
        quat->y = orientation.y;
        quat->z = orientation.z;
        quat->w = orientation.w;
        return static_cast<int>(err);
    }

    /*
    Camera settings
    */

    INTERFACE_API bool sl_one_is_camera_setting_supported(int camera_id, enum SL_VIDEO_SETTINGS setting) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.isCameraSettingSupported(static_cast<sl::VIDEO_SETTINGS>(setting)) : false;
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_set_camera_settings(int camera_id, enum SL_VIDEO_SETTINGS mode, int value) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        return static_cast<SL_ERROR_CODE>(c->zed.setCameraSettings(static_cast<sl::VIDEO_SETTINGS>(mode), value));
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_set_camera_settings_min_max(int camera_id, enum SL_VIDEO_SETTINGS mode, int min, int max) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        return static_cast<SL_ERROR_CODE>(c->zed.setCameraSettings(static_cast<sl::VIDEO_SETTINGS>(mode), min, max));
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_set_roi_for_aec_agc(int camera_id, struct SL_Rect* roi, bool reset) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!roi) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        const sl::Rect rect(roi->x, roi->y, roi->width, roi->height);
        return static_cast<SL_ERROR_CODE>(c->zed.setCameraSettings(sl::VIDEO_SETTINGS::AEC_AGC_ROI, rect, reset));
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_set_camera_settings_color_matrix(int camera_id, enum SL_VIDEO_SETTINGS mode, struct SL_Matrix3f* matrix) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!matrix) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        return static_cast<SL_ERROR_CODE>(c->zed.setCameraSettings(static_cast<sl::VIDEO_SETTINGS>(mode), sl::Matrix3f(matrix->p)));
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_get_camera_settings(int camera_id, enum SL_VIDEO_SETTINGS mode, int* value) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!value) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        return static_cast<SL_ERROR_CODE>(c->zed.getCameraSettings(static_cast<sl::VIDEO_SETTINGS>(mode), *value));
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_get_camera_settings_min_max(int camera_id, enum SL_VIDEO_SETTINGS mode, int* minvalue, int* maxvalue) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!minvalue || !maxvalue) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        return static_cast<SL_ERROR_CODE>(c->zed.getCameraSettings(static_cast<sl::VIDEO_SETTINGS>(mode), *minvalue, *maxvalue));
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_get_roi_for_aec_agc(int camera_id, struct SL_Rect* roi) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!roi) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        sl::Rect rect;
        const sl::ERROR_CODE err = c->zed.getCameraSettings(sl::VIDEO_SETTINGS::AEC_AGC_ROI, rect);
        roi->x = static_cast<int>(rect.x);
        roi->y = static_cast<int>(rect.y);
        roi->width = static_cast<int>(rect.width);
        roi->height = static_cast<int>(rect.height);
        return static_cast<SL_ERROR_CODE>(err);
    }

    /*
    Recording
    */

    INTERFACE_API int sl_one_enable_recording(int camera_id, const char* filename, enum SL_SVO_COMPRESSION_MODE compression_mode, unsigned int bitrate, int target_fps, bool transcode,
        unsigned char encryption_key[256], enum SL_SVO_ENCODING_PRESET encoding_preset) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!filename) return INVALID_PARAMETERS;

        SL_RecordingParameters params;
        memset(&params, 0, sizeof(params));
        strncpy(reinterpret_cast<char*>(params.video_filename), filename, sizeof(params.video_filename) - 1);
        params.compression_mode = compression_mode;
        params.bitrate = bitrate;
        params.target_framerate = static_cast<unsigned int>(std::max(target_fps, 0));
        params.transcode_streaming_input = transcode;
        if (encryption_key) memcpy(params.encryption_key, encryption_key, sizeof(params.encryption_key));
        params.encoding_preset = encoding_preset;
        return static_cast<int>(c->enableRecording(&params));
    }

    INTERFACE_API int sl_one_enable_recording_from_params(int camera_id, struct SL_RecordingParameters* recording_parameters) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        if (!recording_parameters) return INVALID_PARAMETERS;
        return static_cast<int>(c->enableRecording(recording_parameters));
    }

    INTERFACE_API struct SL_RecordingStatus* sl_one_get_recording_status(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getRecordingStatus() : nullptr;
    }

    INTERFACE_API void sl_one_disable_recording(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (c) c->disableRecording();
    }

    INTERFACE_API void sl_one_pause_recording(int camera_id, bool status) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (c) c->zed.pauseRecording(status);
    }

    /*
    SVO
    */

    INTERFACE_API enum SL_ERROR_CODE sl_one_ingest_data_into_svo(int camera_id, struct SL_SVOData* data) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!data || !data->key || !data->content) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        return static_cast<SL_ERROR_CODE>(c->ingestDataIntoSVO(data));
    }

    INTERFACE_API int sl_one_get_svo_data_size(int camera_id, char key[128], unsigned long long ts_begin, unsigned long long ts_end) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c || !key) return -1;
        return c->getSVODataSize(key, ts_begin, ts_end);
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_retrieve_svo_data(int camera_id, char* key, int nb_data, struct SL_SVOData** data, unsigned long long ts_begin, unsigned long long ts_end) {
        // Unused: sl_one_get_svo_data_size() already fetched the data for this key and range.
        (void)key;
        (void)ts_begin;
        (void)ts_end;
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        if (!data) return SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS;
        return static_cast<SL_ERROR_CODE>(c->retrieveSVOData(nb_data, data));
    }

    INTERFACE_API int sl_one_get_svo_data_keys_size(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getSVODataKeysSize() : -1;
    }

    INTERFACE_API void sl_one_get_svo_data_keys(int camera_id, int nb_keys, char** keys) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (c && keys) c->getSVODataKeys(nb_keys, keys);
    }

    INTERFACE_API enum SL_ERROR_CODE sl_one_set_svo_position(int camera_id, int position) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED;
        return static_cast<SL_ERROR_CODE>(c->setSVOPosition(position));
    }

    INTERFACE_API int sl_one_get_svo_position(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getSVOPosition() : -1;
    }

    INTERFACE_API int sl_one_get_svo_position_at_timestamp(int camera_id, unsigned long long timestamp) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getSVOPositionAtTimestamp(sl::Timestamp(timestamp)) : -1;
    }

    INTERFACE_API int sl_one_get_svo_number_of_frames(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getSVONumberOfFrames() : -1;
    }

    /*
    Timing
    */

    INTERFACE_API float sl_one_get_current_fps(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getCurrentFPS() : -1.f;
    }

    INTERFACE_API unsigned int sl_one_get_frame_dropped_count(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getFrameDroppedCount() : 0;
    }

    INTERFACE_API unsigned long long sl_one_get_image_timestamp(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getTimestamp(sl::TIME_REFERENCE::IMAGE).getNanoseconds() : 0ULL;
    }

    INTERFACE_API unsigned long long sl_one_get_current_timestamp(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getTimestamp(sl::TIME_REFERENCE::CURRENT).getNanoseconds() : 0ULL;
    }

    INTERFACE_API unsigned long long sl_one_get_timestamp(int camera_id, enum SL_TIME_REFERENCE time_reference) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->zed.getTimestamp(static_cast<sl::TIME_REFERENCE>(time_reference)).getNanoseconds() : 0ULL;
    }

    /*
    Streaming
    */

    INTERFACE_API int sl_one_enable_streaming(int camera_id, enum SL_STREAMING_CODEC codec, unsigned int bitrate, unsigned short port, int gop_size, int adaptative_bitrate, int chunk_size, int target_framerate) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        return static_cast<int>(c->enableStreaming(static_cast<sl::STREAMING_CODEC>(codec), bitrate, port, gop_size, adaptative_bitrate != 0, chunk_size, target_framerate));
    }

    INTERFACE_API void sl_one_disable_streaming(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (c) c->zed.disableStreaming();
    }

    INTERFACE_API int sl_one_is_streaming_enabled(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return (c && c->zed.isStreamingEnabled()) ? 1 : 0;
    }

    INTERFACE_API struct SL_StreamingParameters* sl_one_get_streaming_parameters(int camera_id) {
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        return c ? c->getStreamingParameters() : nullptr;
    }

    INTERFACE_API int sl_one_retrieve_encoded_stream_packet(int camera_id, enum SL_ENCODED_STREAM_SOURCE source, struct SL_EncodedStreamPacket* out_packet) {
        if (!out_packet) return INVALID_PARAMETERS;
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (!c) return NOT_INITIALIZED;
        return static_cast<int>(c->retrieveEncodedStreamPacket(static_cast<sl::ENCODED_STREAM_SOURCE>(source), out_packet));
    }

    INTERFACE_API void sl_one_get_encoded_streams_info(int camera_id, struct SL_EncodedStreamInfo out_infos[SL_ENCODED_STREAM_SOURCE_COUNT]) {
        if (!out_infos) return;
        for (int i = 0; i < SL_ENCODED_STREAM_SOURCE_COUNT; i++) {
            memset(&out_infos[i], 0, sizeof(out_infos[i]));
            out_infos[i].source = static_cast<SL_ENCODED_STREAM_SOURCE>(i);
        }
        ZEDOneController* c = ZEDOneController::getOpened(camera_id);
        if (c) c->getEncodedStreamsInfo(out_infos);
    }

#ifdef __cplusplus
}
#endif
