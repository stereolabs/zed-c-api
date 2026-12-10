#include "sl/c_api/ZEDOneController.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

std::mutex& instancesMutex() {
    static std::mutex m;
    return m;
}

std::mutex& openMutex() {
    static std::mutex m;
    return m;
}

// The C API hands these buffers to the caller, who releases them with sl_free(), i.e. free().
template <typename T>
T* allocZeroed(size_t count = 1) {
    return static_cast<T*>(calloc(count, sizeof(T)));
}

char* dupBytes(const char* src, size_t size) {
    char* out = static_cast<char*>(malloc(size + 1));
    if (!out) return nullptr;
    if (size) memcpy(out, src, size);
    out[size] = '\0';
    return out;
}

// Fixed-size C arrays are not guaranteed to be NUL-terminated.
std::string boundedString(const unsigned char* src, size_t capacity) {
    const char* s = reinterpret_cast<const char*>(src);
    size_t len = 0;
    while (len < capacity && s[len] != '\0') ++len;
    return std::string(s, len);
}

void copyBounded(unsigned char* dst, size_t capacity, const sl::String& src) {
    memset(dst, 0, capacity);
    memcpy(dst, src.c_str(), std::min(src.size(), capacity - 1));
}

sl::String optionalString(const char* s) {
    return sl::String(s ? s : "");
}

void toSDK(sl::InitParametersOne& out, const SL_InitParametersOne* in, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
    out = sl::InitParametersOne();
    if (in) {
        out.camera_resolution = static_cast<sl::RESOLUTION>(in->resolution);
        out.camera_fps = in->camera_fps;
        out.camera_image_flip = static_cast<int>(in->camera_image_flip);
        out.svo_real_time_mode = in->svo_real_time_mode;
        out.coordinate_units = static_cast<sl::UNIT>(in->coordinate_unit);
        out.coordinate_system = static_cast<sl::COORDINATE_SYSTEM>(in->coordinate_system);
        out.sdk_gpu_id = in->sdk_gpu_id;
        out.sdk_verbose = in->sdk_verbose;
        out.async_grab_camera_recovery = in->async_grab_camera_recovery;
        out.enable_hdr = in->enable_hdr;
        out.svo_decryption_key = sl::String(boundedString(in->svo_decryption_key, sizeof(in->svo_decryption_key)).c_str());
        out.imu_accelerometer_range = static_cast<sl::ACCELEROMETER_RANGE>(in->imu_accelerometer_range);
        out.imu_gyroscope_range = static_cast<sl::GYROSCOPE_RANGE>(in->imu_gyroscope_range);
        out.imu_sampling_rate = static_cast<sl::IMU_SAMPLING_RATE>(in->imu_sampling_rate);
    }
    out.sdk_verbose_log_file = optionalString(output_file);
    out.optional_settings_path = optionalString(opt_settings_path);
    out.optional_opencv_calibration_file = optionalString(opencv_calib_path);
}

SL_CameraParameters toC(const sl::CameraParameters& in) {
    SL_CameraParameters out;
    memset(&out, 0, sizeof(out));
    out.fx = in.fx;
    out.fy = in.fy;
    out.cx = in.cx;
    out.cy = in.cy;
    memcpy(out.disto, in.disto, sizeof(out.disto));
    out.v_fov = in.v_fov;
    out.h_fov = in.h_fov;
    out.d_fov = in.d_fov;
    out.image_size.width = static_cast<int>(in.image_size.width);
    out.image_size.height = static_cast<int>(in.image_size.height);
    out.focal_length_metric = in.focal_length_metric;
    out.lens_distortion_model = static_cast<SL_LENS_DISTORTION_MODEL>(in.lens_distortion_model);
    return out;
}

SL_SensorParameters toC(const sl::SensorParameters& in) {
    SL_SensorParameters out;
    memset(&out, 0, sizeof(out));
    out.type = static_cast<SL_SENSOR_TYPE>(in.type);
    out.resolution = in.resolution;
    out.sampling_rate = in.sampling_rate;
    out.range.x = in.range.x;
    out.range.y = in.range.y;
    out.noise_density = in.noise_density;
    out.random_walk = in.random_walk;
    out.sensor_unit = static_cast<SL_SENSORS_UNIT>(in.sensor_unit);
    out.is_available = in.isAvailable;
    return out;
}

SL_SensorsConfiguration toC(const sl::SensorsConfiguration& in) {
    SL_SensorsConfiguration out;
    memset(&out, 0, sizeof(out));
    out.firmware_version = in.firmware_version;

    const sl::Orientation cam_imu_rot = in.camera_imu_transform.getOrientation();
    const sl::Translation cam_imu_trans = in.camera_imu_transform.getTranslation();
    out.camera_ium_rotation.x = cam_imu_rot.x;
    out.camera_ium_rotation.y = cam_imu_rot.y;
    out.camera_ium_rotation.z = cam_imu_rot.z;
    out.camera_ium_rotation.w = cam_imu_rot.w;
    out.camera_imu_translation.x = cam_imu_trans.x;
    out.camera_imu_translation.y = cam_imu_trans.y;
    out.camera_imu_translation.z = cam_imu_trans.z;

    const sl::Orientation imu_mag_rot = in.imu_magnetometer_transform.getOrientation();
    const sl::Translation imu_mag_trans = in.imu_magnetometer_transform.getTranslation();
    out.ium_magnetometer_rotation.x = imu_mag_rot.x;
    out.ium_magnetometer_rotation.y = imu_mag_rot.y;
    out.ium_magnetometer_rotation.z = imu_mag_rot.z;
    out.ium_magnetometer_rotation.w = imu_mag_rot.w;
    out.ium_magnetometer_translation.x = imu_mag_trans.x;
    out.ium_magnetometer_translation.y = imu_mag_trans.y;
    out.ium_magnetometer_translation.z = imu_mag_trans.z;

    out.accelerometer_parameters = toC(in.accelerometer_parameters);
    out.gyroscope_parameters = toC(in.gyroscope_parameters);
    out.magnetometer_parameters = toC(in.magnetometer_parameters);
    out.barometer_parameters = toC(in.barometer_parameters);
    return out;
}

float temperatureAt(const sl::SensorsData::TemperatureData& in, sl::SensorsData::TemperatureData::SENSOR_LOCATION location) {
    auto it = in.temperature_map.find(location);
    // -100 marks an unreported temperature.
    return it != in.temperature_map.end() ? it->second : -100.f;
}

void toC(SL_SensorsData& out, const sl::SensorsData& in) {
    memset(&out, 0, sizeof(out));
    out.camera_moving_state = static_cast<int>(in.camera_moving_state);
    out.image_sync_trigger = in.image_sync_trigger;

    out.imu.is_available = in.imu.is_available;
    out.imu.timestamp_ns = in.imu.timestamp.getNanoseconds();
    out.imu.angular_velocity.x = in.imu.angular_velocity.x;
    out.imu.angular_velocity.y = in.imu.angular_velocity.y;
    out.imu.angular_velocity.z = in.imu.angular_velocity.z;
    out.imu.angular_velocity_unc.x = in.imu.angular_velocity_uncalibrated.x;
    out.imu.angular_velocity_unc.y = in.imu.angular_velocity_uncalibrated.y;
    out.imu.angular_velocity_unc.z = in.imu.angular_velocity_uncalibrated.z;
    out.imu.linear_acceleration.x = in.imu.linear_acceleration.x;
    out.imu.linear_acceleration.y = in.imu.linear_acceleration.y;
    out.imu.linear_acceleration.z = in.imu.linear_acceleration.z;
    out.imu.linear_acceleration_unc.x = in.imu.linear_acceleration_uncalibrated.x;
    out.imu.linear_acceleration_unc.y = in.imu.linear_acceleration_uncalibrated.y;
    out.imu.linear_acceleration_unc.z = in.imu.linear_acceleration_uncalibrated.z;
    const sl::Orientation orientation = in.imu.pose.getOrientation();
    out.imu.orientation.x = orientation.x;
    out.imu.orientation.y = orientation.y;
    out.imu.orientation.z = orientation.z;
    out.imu.orientation.w = orientation.w;
    for (int i = 0; i < 9; i++) {
        out.imu.angular_velocity_convariance.p[i] = in.imu.angular_velocity_covariance.r[i];
        out.imu.linear_acceleration_convariance.p[i] = in.imu.linear_acceleration_covariance.r[i];
        out.imu.orientation_covariance.p[i] = in.imu.pose_covariance.r[i];
    }
    out.imu.effective_rate = in.imu.effective_rate;

    out.barometer.is_available = in.barometer.is_available;
    out.barometer.timestamp_ns = in.barometer.timestamp.getNanoseconds();
    out.barometer.pressure = in.barometer.pressure;
    out.barometer.relative_altitude = in.barometer.relative_altitude;
    out.barometer.effective_rate = in.barometer.effective_rate;

    out.magnetometer.is_available = in.magnetometer.is_available;
    out.magnetometer.timestamp_ns = in.magnetometer.timestamp.getNanoseconds();
    out.magnetometer.magnetic_field_unc.x = in.magnetometer.magnetic_field_uncalibrated.x;
    out.magnetometer.magnetic_field_unc.y = in.magnetometer.magnetic_field_uncalibrated.y;
    out.magnetometer.magnetic_field_unc.z = in.magnetometer.magnetic_field_uncalibrated.z;
    out.magnetometer.magnetic_field_c.x = in.magnetometer.magnetic_field_calibrated.x;
    out.magnetometer.magnetic_field_c.y = in.magnetometer.magnetic_field_calibrated.y;
    out.magnetometer.magnetic_field_c.z = in.magnetometer.magnetic_field_calibrated.z;
    out.magnetometer.effective_rate = in.magnetometer.effective_rate;
    out.magnetometer.magnetic_heading = in.magnetometer.magnetic_heading;
    out.magnetometer.magnetic_heading_state = static_cast<SL_HEADING_STATE>(in.magnetometer.magnetic_heading_state);
    out.magnetometer.magnetic_heading_accuracy = in.magnetometer.magnetic_heading_accuracy;

    typedef sl::SensorsData::TemperatureData::SENSOR_LOCATION Location;
    out.temperature.imu_temp = temperatureAt(in.temperature, Location::IMU);
    out.temperature.barometer_temp = temperatureAt(in.temperature, Location::BAROMETER);
    out.temperature.onboard_left_temp = temperatureAt(in.temperature, Location::ONBOARD_LEFT);
    out.temperature.onboard_right_temp = temperatureAt(in.temperature, Location::ONBOARD_RIGHT);
}

}  // namespace

ZEDOneController* ZEDOneController::instance[MAX_CAMERA_PLUGIN] = {};

ZEDOneController* ZEDOneController::get(int id) {
    if (id < 0 || id >= MAX_CAMERA_PLUGIN) return nullptr;
    std::lock_guard<std::mutex> lock(instancesMutex());
    if (!instance[id]) instance[id] = new ZEDOneController();
    return instance[id];
}

ZEDOneController* ZEDOneController::getOpened(int id) {
    if (id < 0 || id >= MAX_CAMERA_PLUGIN) return nullptr;
    ZEDOneController* controller;
    {
        std::lock_guard<std::mutex> lock(instancesMutex());
        controller = instance[id];
    }
    return (controller && controller->zed.isOpened()) ? controller : nullptr;
}

bool ZEDOneController::isNotCreated(int id) {
    if (id < 0 || id >= MAX_CAMERA_PLUGIN) return true;
    std::lock_guard<std::mutex> lock(instancesMutex());
    return instance[id] == nullptr;
}

void ZEDOneController::destroyInstance(int id) {
    if (id < 0 || id >= MAX_CAMERA_PLUGIN) return;
    ZEDOneController* controller;
    {
        std::lock_guard<std::mutex> lock(instancesMutex());
        controller = instance[id];
        instance[id] = nullptr;
    }
    delete controller;
}

ZEDOneController::~ZEDOneController() {
    close();
}

void ZEDOneController::close() {
    std::lock_guard<std::mutex> lock(sdk_mutex);
    zed.close();
    sensors_data_batch.clear();
    is_sensors_batch_ready = false;
    svo_data.clear();
    is_svo_data_ready = false;
}

void ZEDOneController::prepare(const SL_InitParametersOne* params, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
    toSDK(init_params, params, output_file, opt_settings_path, opencv_calib_path);
    camera_device_id = params ? params->camera_device_id : 0;
}

int ZEDOneController::open() {
    sl::ERROR_CODE err;
    {
        std::lock_guard<std::mutex> lock(openMutex());
        err = zed.open(init_params);
    }
    if (err != sl::ERROR_CODE::SUCCESS)
        zed.close();
    return static_cast<int>(err);
}

int ZEDOneController::initFromLive(SL_InitParametersOne* params, unsigned int serial_number, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
    // An opened camera is left as is: close it first to apply new parameters.
    if (zed.isOpened()) return static_cast<int>(sl::ERROR_CODE::SUCCESS);

    prepare(params, output_file, opt_settings_path, opencv_calib_path);
    if (serial_number > 0)
        init_params.input.setFromSerialNumber(serial_number);
    else
        init_params.input.setFromCameraID(camera_device_id, sl::BUS_TYPE::AUTO);
    return open();
}

int ZEDOneController::initFromSVO(SL_InitParametersOne* params, const char* path_svo, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
    if (zed.isOpened()) return static_cast<int>(sl::ERROR_CODE::SUCCESS);
    if (!path_svo || path_svo[0] == '\0') return static_cast<int>(sl::ERROR_CODE::INVALID_SVO_FILE);

    prepare(params, output_file, opt_settings_path, opencv_calib_path);
    init_params.input.setFromSVOFile(sl::String(path_svo));
    return open();
}

int ZEDOneController::initFromStream(SL_InitParametersOne* params, const char* ip, int port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path) {
    if (zed.isOpened()) return static_cast<int>(sl::ERROR_CODE::SUCCESS);
    if (!ip || ip[0] == '\0') return static_cast<int>(sl::ERROR_CODE::CAMERA_NOT_DETECTED);

    prepare(params, output_file, opt_settings_path, opencv_calib_path);
    init_params.input.setFromStream(sl::String(ip), static_cast<unsigned short>(port));
    return open();
}

int ZEDOneController::initFromBus(SL_InitParametersOne* params, unsigned int serial_number, int bus_port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path, sl::BUS_TYPE bus_type) {
    if (zed.isOpened()) return static_cast<int>(sl::ERROR_CODE::SUCCESS);

    prepare(params, output_file, opt_settings_path, opencv_calib_path);
    if (bus_port >= 0) {
        // One port argument, one setter per bus: they resolve to distinct inputs downstream.
        switch (bus_type) {
        case sl::BUS_TYPE::MIPI: init_params.input.setFromMIPIPort(bus_port); break;
        case sl::BUS_TYPE::HOLOSCAN: init_params.input.setFromHoloscanPort(bus_port); break;
        default: init_params.input.setFromGMSLPort(bus_port); break;
        }
    } else if (serial_number > 0) {
        init_params.input.setFromSerialNumber(serial_number);
    } else {
        init_params.input.setFromCameraID(camera_device_id, bus_type);
    }
    return open();
}

sl::ERROR_CODE ZEDOneController::grab() {
    std::lock_guard<std::mutex> lock(sdk_mutex);
    return zed.grab();
}

sl::ERROR_CODE ZEDOneController::setSVOPosition(int position) {
    std::lock_guard<std::mutex> lock(sdk_mutex);
    return zed.setSVOPosition(position);
}

SL_InitParametersOne* ZEDOneController::getInitParameters() {
    SL_InitParametersOne* out = allocZeroed<SL_InitParametersOne>();
    if (!out) return nullptr;

    const sl::InitParametersOne in = zed.getInitParameters();
    out->input_type = static_cast<SL_INPUT_TYPE>(zed.getCameraInformation().input_type);
    out->resolution = static_cast<SL_RESOLUTION>(in.camera_resolution);
    out->camera_fps = in.camera_fps;
    out->camera_device_id = camera_device_id;
    out->camera_image_flip = static_cast<SL_FLIP_MODE>(in.camera_image_flip);
    out->svo_real_time_mode = in.svo_real_time_mode;
    out->coordinate_unit = static_cast<SL_UNIT>(in.coordinate_units);
    out->coordinate_system = static_cast<SL_COORDINATE_SYSTEM>(in.coordinate_system);
    out->sdk_gpu_id = in.sdk_gpu_id;
    out->sdk_verbose = in.sdk_verbose;
    out->async_grab_camera_recovery = in.async_grab_camera_recovery;
    out->enable_hdr = in.enable_hdr;
    out->imu_accelerometer_range = static_cast<SL_ACCELEROMETER_RANGE>(in.imu_accelerometer_range);
    out->imu_gyroscope_range = static_cast<SL_GYROSCOPE_RANGE>(in.imu_gyroscope_range);
    out->imu_sampling_rate = static_cast<SL_IMU_SAMPLING_RATE>(in.imu_sampling_rate);
    return out;
}

SL_CameraOneInformation* ZEDOneController::getCameraInformation(int width, int height) {
    SL_CameraOneInformation* out = allocZeroed<SL_CameraOneInformation>();
    if (!out) return nullptr;

    const sl::CameraOneInformation in = zed.getCameraInformation(sl::Resolution(std::max(width, 0), std::max(height, 0)));
    out->serial_number = in.serial_number;
    out->camera_model = static_cast<SL_MODEL>(in.camera_model);
    out->input_type = static_cast<SL_INPUT_TYPE>(in.input_type);
    out->camera_configuration.calibration_parameters = toC(in.camera_configuration.calibration_parameters);
    out->camera_configuration.calibration_parameters_raw = toC(in.camera_configuration.calibration_parameters_raw);
    out->camera_configuration.firmware_version = in.camera_configuration.firmware_version;
    out->camera_configuration.fps = in.camera_configuration.fps;
    out->camera_configuration.resolution.width = static_cast<int>(in.camera_configuration.resolution.width);
    out->camera_configuration.resolution.height = static_cast<int>(in.camera_configuration.resolution.height);
    out->sensors_configuration = toC(in.sensors_configuration);
    return out;
}

SL_CameraParameters* ZEDOneController::getCalibrationParameters(bool raw) {
    SL_CameraParameters* out = allocZeroed<SL_CameraParameters>();
    if (!out) return nullptr;

    const sl::CameraOneConfiguration config = zed.getCameraInformation().camera_configuration;
    *out = toC(raw ? config.calibration_parameters_raw : config.calibration_parameters);
    return out;
}

SL_SensorsConfiguration* ZEDOneController::getSensorsConfiguration() {
    SL_SensorsConfiguration* out = allocZeroed<SL_SensorsConfiguration>();
    if (!out) return nullptr;

    *out = toC(zed.getCameraInformation().sensors_configuration);
    return out;
}

sl::ERROR_CODE ZEDOneController::getSensorsData(SL_SensorsData* data, sl::TIME_REFERENCE time_reference) {
    sl::SensorsData sensors_data;
    const sl::ERROR_CODE err = zed.getSensorsData(sensors_data, time_reference);
    toC(*data, sensors_data);
    return err;
}

sl::ERROR_CODE ZEDOneController::getSensorsDataBatchCount(int* count) {
    // The SDK appends to the vector instead of refilling it.
    sensors_data_batch.clear();
    const sl::ERROR_CODE err = zed.getSensorsDataBatch(sensors_data_batch);
    is_sensors_batch_ready = (err == sl::ERROR_CODE::SUCCESS);
    *count = is_sensors_batch_ready ? static_cast<int>(sensors_data_batch.size()) : 0;
    return err;
}

sl::ERROR_CODE ZEDOneController::getSensorsDataBatch(SL_SensorsData** data) {
    if (!is_sensors_batch_ready) return sl::ERROR_CODE::FAILURE;

    *data = nullptr;
    const size_t size = sensors_data_batch.size();
    if (size > 0) {
        SL_SensorsData* batch = allocZeroed<SL_SensorsData>(size);
        if (!batch) return sl::ERROR_CODE::FAILURE;
        for (size_t i = 0; i < size; i++)
            toC(batch[i], sensors_data_batch[i]);
        *data = batch;
    }
    is_sensors_batch_ready = false;
    return sl::ERROR_CODE::SUCCESS;
}

sl::ERROR_CODE ZEDOneController::enableRecording(const SL_RecordingParameters* params) {
    sl::RecordingParameters rec_params;
    rec_params.video_filename = sl::String(boundedString(params->video_filename, sizeof(params->video_filename)).c_str());
    rec_params.compression_mode = static_cast<sl::SVO_COMPRESSION_MODE>(params->compression_mode);
    rec_params.bitrate = params->bitrate;
    rec_params.target_framerate = params->target_framerate;
    rec_params.transcode_streaming_input = params->transcode_streaming_input;
    rec_params.encryption_key = sl::String(boundedString(params->encryption_key, sizeof(params->encryption_key)).c_str());
    rec_params.encoding_preset = static_cast<sl::SVO_ENCODING_PRESET>(params->encoding_preset);

    std::lock_guard<std::mutex> lock(sdk_mutex);
    return zed.enableRecording(rec_params);
}

void ZEDOneController::disableRecording() {
    std::lock_guard<std::mutex> lock(sdk_mutex);
    zed.disableRecording();
}

SL_RecordingStatus* ZEDOneController::getRecordingStatus() {
    SL_RecordingStatus* out = allocZeroed<SL_RecordingStatus>();
    if (!out) return nullptr;

    const sl::RecordingStatus in = zed.getRecordingStatus();
    out->is_recording = in.is_recording;
    out->is_paused = in.is_paused;
    out->status = in.status;
    out->current_compression_time = in.current_compression_time;
    out->current_compression_ratio = in.current_compression_ratio;
    out->average_compression_time = in.average_compression_time;
    out->average_compression_ratio = in.average_compression_ratio;
    out->number_frames_ingested = in.number_frames_ingested;
    out->number_frames_encoded = in.number_frames_encoded;
    return out;
}

sl::ERROR_CODE ZEDOneController::ingestDataIntoSVO(const SL_SVOData* data) {
    // Content may be binary: honour the sizes and fall back to strlen only when they are unset.
    const size_t key_size = data->key_size > 0 ? static_cast<size_t>(data->key_size) : strlen(data->key);
    const size_t content_size = data->content_size > 0 ? static_cast<size_t>(data->content_size) : strlen(data->content);

    sl::SVOData sdk_data;
    sdk_data.timestamp_ns = sl::Timestamp(data->timestamp_ns);
    sdk_data.key = std::string(data->key, key_size);
    sdk_data.setContent(std::string(data->content, content_size));
    return zed.ingestDataIntoSVO(sdk_data);
}

int ZEDOneController::getSVODataSize(const char* key, unsigned long long ts_begin, unsigned long long ts_end) {
    svo_data.clear();
    is_svo_data_ready = false;
    if (zed.retrieveSVOData(std::string(key), svo_data, sl::Timestamp(ts_begin), sl::Timestamp(ts_end)) != sl::ERROR_CODE::SUCCESS)
        return -1;
    is_svo_data_ready = true;
    return static_cast<int>(svo_data.size());
}

sl::ERROR_CODE ZEDOneController::retrieveSVOData(int nb_data, SL_SVOData** data) {
    if (!is_svo_data_ready) return sl::ERROR_CODE::FAILURE;

    int idx = 0;
    for (std::map<sl::Timestamp, sl::SVOData>::const_iterator it = svo_data.begin(); it != svo_data.end() && idx < nb_data; ++it, ++idx) {
        SL_SVOData* entry = allocZeroed<SL_SVOData>();
        if (!entry) break;
        std::string content;
        it->second.getContent(content);
        entry->timestamp_ns = it->second.timestamp_ns.getNanoseconds();
        entry->key = dupBytes(it->second.key.data(), it->second.key.size());
        entry->key_size = static_cast<int>(it->second.key.size());
        entry->content = dupBytes(content.data(), content.size());
        entry->content_size = static_cast<int>(content.size());
        data[idx] = entry;
    }
    is_svo_data_ready = false;
    return sl::ERROR_CODE::SUCCESS;
}

int ZEDOneController::getSVODataKeysSize() {
    return static_cast<int>(zed.getSVODataKeys().size());
}

void ZEDOneController::getSVODataKeys(int nb_keys, char** keys) {
    const std::vector<std::string> sdk_keys = zed.getSVODataKeys();
    for (int i = 0; i < nb_keys; i++)
        keys[i] = (static_cast<size_t>(i) < sdk_keys.size()) ? dupBytes(sdk_keys[i].data(), sdk_keys[i].size()) : nullptr;
}

sl::ERROR_CODE ZEDOneController::enableStreaming(sl::STREAMING_CODEC codec, unsigned int bitrate, unsigned short port, int gop_size, bool adaptative_bitrate, int chunk_size, int target_framerate) {
    sl::StreamingParameters params;
    params.codec = codec;
    params.bitrate = bitrate;
    params.port = port;
    params.gop_size = gop_size;
    params.adaptative_bitrate = adaptative_bitrate;
    params.chunk_size = chunk_size;
    params.target_framerate = target_framerate;

    std::lock_guard<std::mutex> lock(sdk_mutex);
    return zed.enableStreaming(params);
}

SL_StreamingParameters* ZEDOneController::getStreamingParameters() {
    SL_StreamingParameters* out = allocZeroed<SL_StreamingParameters>();
    if (!out) return nullptr;

    const sl::StreamingParameters in = zed.getStreamingParameters();
    out->codec = static_cast<SL_STREAMING_CODEC>(in.codec);
    out->port = in.port;
    out->bitrate = in.bitrate;
    out->gop_size = in.gop_size;
    out->adaptative_bitrate = in.adaptative_bitrate;
    out->chunk_size = in.chunk_size;
    out->target_framerate = in.target_framerate;
    return out;
}

sl::ERROR_CODE ZEDOneController::retrieveEncodedStreamPacket(sl::ENCODED_STREAM_SOURCE source, SL_EncodedStreamPacket* out_packet) {
    sl::EncodedStreamPacket packet;
    const sl::ERROR_CODE err = zed.retrieveEncodedStreamPacket(packet, source);
    if (err != sl::ERROR_CODE::SUCCESS) return err;

    out_packet->data = packet.data;
    out_packet->size = static_cast<uint64_t>(packet.size);
    out_packet->timestamp_ns = packet.timestamp.getNanoseconds();
    out_packet->codec = static_cast<SL_STREAMING_CODEC>(packet.codec);
    out_packet->is_keyframe = packet.is_keyframe ? 1 : 0;
    out_packet->source = static_cast<SL_ENCODED_STREAM_SOURCE>(packet.source);
    return sl::ERROR_CODE::SUCCESS;
}

void ZEDOneController::getEncodedStreamsInfo(SL_EncodedStreamInfo out_infos[SL_ENCODED_STREAM_SOURCE_COUNT]) {
    const std::vector<sl::EncodedStreamInfo> infos = zed.getEncodedStreamsInfo();
    for (size_t i = 0; i < infos.size(); i++) {
        const int idx = static_cast<int>(infos[i].source);
        if (idx < 0 || idx >= SL_ENCODED_STREAM_SOURCE_COUNT) continue;
        out_infos[idx].source = static_cast<SL_ENCODED_STREAM_SOURCE>(infos[i].source);
        out_infos[idx].active = infos[i].active ? 1 : 0;
        out_infos[idx].codec = static_cast<SL_STREAMING_CODEC>(infos[i].codec);
        out_infos[idx].bitrate_kbps = infos[i].bitrate_kbps;
        out_infos[idx].is_lossless = infos[i].is_lossless ? 1 : 0;
    }
}
