#ifndef __INTERFACE_ZED_ONE_H
#define __INTERFACE_ZED_ONE_H

#include "types_c.h"
#include <stdbool.h>

/**
 * @file
 * \brief C API for monocular cameras.
 * \note Monocular cameras use their own instance slots: a camera_id given to an sl_one_*() function is independent from the camera_id of the stereo sl_*() functions.
 * \note Images are retrieved into an sl::Mat created with the sl_mat_*() functions: include zed_interface.h for them.
 * \note Buffers documented as belonging to the caller are released with sl_free(), declared in zed_interface.h.
 * */

#ifndef INTERFACE_API
#ifdef _WIN32
#ifdef INTERFACE_NOEXPORT
#define INTERFACE_API
#else
#ifdef INTERFACE_EXPORT
#define INTERFACE_API __declspec(dllexport)
#else
#define INTERFACE_API __declspec(dllimport)
#endif
#endif
#else
#define INTERFACE_API
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

    /**
    \brief Forces unload of all instances.
    */
    INTERFACE_API void sl_one_unload_all_instances(void);

    /**
    \brief Forces unload of one instance.
    \param camera_id : id of the instance to unload.
    */
    INTERFACE_API void sl_one_unload_instance(int camera_id);

    /**
    \brief Creates the camera instance for the given id, without opening it.
    \param camera_id : id of the camera to be added.
    \return true if the instance has been created.
    \return false if it already exists or if \p camera_id is outside [0, MAX_CAMERA_PLUGIN).
    \note Opening a camera creates its instance if needed: calling this function first is optional.
    */
    INTERFACE_API bool sl_one_create_camera(int camera_id);

    /**
    \brief Returns an opaque pointer to the ZEDOneController instance for the given camera.
    \param camera_id : Id of the camera.
    \return Pointer to the ZEDOneController, or nullptr if the camera has not been created yet.
    */
    INTERFACE_API void* sl_one_get_camera_handle(int camera_id);

    /**
    \brief Reports if the camera has been successfully opened.
    \param camera_id : Id of the camera.
    \return true if the ZED camera is already setup, otherwise false.
    */
    INTERFACE_API bool sl_one_is_opened(int camera_id);

    /**
    \brief Opens the ZED camera from the provided SL_InitParametersOne.
    \param camera_id : Id of the camera to open.
    \param init_parameters : A structure containing all the initial parameters. Default: a preset of SL_InitParametersOne.
    \param serial_number : Serial number of the camera to open.
    \param path_svo : Filename of the svo to read (for SVO input).
    \param ip : IP of the camera to open (for Stream input).
    \param stream_port : Port of the camera to open (for Stream input).
    \param bus_port : Physical port the camera is plugged into, on whichever bus SL_InitParametersOne::input_type selects: the GMSL port, the port of the MIPI capture card or the Holoscan port. Default: -1 (selects the camera by serial number or camera id).
    \param output_file : ZED SDK verbose log file. Redirect the SDK verbose message to the file.
    \param opt_settings_path[optional] : Directory where the SDK looks for the SN<XXXX>.conf calibration file. The trailing separator is optional. If the file is not found there, the default settings directory is used instead and a warning is reported in the SDK log.
    \param opencv_calib_path[optional] : openCV calibration file.
    \return An error code giving information about the internal process. If \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" (0) is returned, the camera is ready to use. Every other code indicates an error and the program should be stopped.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if \p camera_id is outside [0, MAX_CAMERA_PLUGIN).
    */
    INTERFACE_API int sl_one_open_camera(int camera_id, struct SL_InitParametersOne* init_parameters, const unsigned int serial_number, const char* path_svo, const char* ip,
        int stream_port, int bus_port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);

    /**
    \brief Opens the ZED camera from the provided SL_InitParametersOne using its camera ID.
    \param camera_id : Id of the camera to open.
    \param init_parameters : A structure containing all the initial parameters. Default: a preset of SL_InitParametersOne.
    \param output_file : ZED SDK verbose log file. Redirect the SDK verbose message to the file.
    \param opt_settings_path[optional] : Directory where the SDK looks for the SN<XXXX>.conf calibration file. The trailing separator is optional. If the file is not found there, the default settings directory is used instead and a warning is reported in the SDK log.
    \param opencv_calib_path[optional] : openCV calibration file.
    \return An error code giving information about the internal process. If \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" (0) is returned, the camera is ready to use. Every other code indicates an error and the program should be stopped.
    */
    INTERFACE_API int sl_one_open_camera_from_camera_id(int camera_id, struct SL_InitParametersOne* init_parameters, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);

    /**
    \brief Opens the ZED camera from the provided SL_InitParametersOne using its serial number.
    \param camera_id : Id of the camera to open.
    \param init_parameters : A structure containing all the initial parameters. Default: a preset of SL_InitParametersOne.
    \param serial_number : Serial number of the camera to open.
    \param output_file : ZED SDK verbose log file. Redirect the SDK verbose message to the file.
    \param opt_settings_path[optional] : Directory where the SDK looks for the SN<XXXX>.conf calibration file. The trailing separator is optional. If the file is not found there, the default settings directory is used instead and a warning is reported in the SDK log.
    \param opencv_calib_path[optional] : openCV calibration file.
    \return An error code giving information about the internal process. If \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" (0) is returned, the camera is ready to use. Every other code indicates an error and the program should be stopped.
    */
    INTERFACE_API int sl_one_open_camera_from_serial_number(int camera_id, struct SL_InitParametersOne* init_parameters, const unsigned int serial_number, const char* output_file,
        const char* opt_settings_path, const char* opencv_calib_path);

    /**
    \brief Opens the ZED camera from the provided SL_InitParametersOne using an SVO file.
    \param camera_id : Id of the camera to open.
    \param init_parameters : A structure containing all the initial parameters. Default: a preset of SL_InitParametersOne.
    \param path_svo : Filename of the svo to read (for SVO input).
    \param output_file : ZED SDK verbose log file. Redirect the SDK verbose message to the file.
    \param opt_settings_path[optional] : Directory where the SDK looks for the SN<XXXX>.conf calibration file. The trailing separator is optional. If the file is not found there, the default settings directory is used instead and a warning is reported in the SDK log.
    \param opencv_calib_path[optional] : openCV calibration file.
    \return An error code giving information about the internal process. If \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" (0) is returned, the camera is ready to use. Every other code indicates an error and the program should be stopped.
    */
    INTERFACE_API int sl_one_open_camera_from_svo_file(int camera_id, struct SL_InitParametersOne* init_parameters, const char* path_svo, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);

    /**
    \brief Opens the ZED camera from the provided SL_InitParametersOne using its IP and stream port.
    \param camera_id : Id of the camera to open.
    \param init_parameters : A structure containing all the initial parameters. Default: a preset of SL_InitParametersOne.
    \param ip : IP of the camera to open (for Stream input).
    \param stream_port : Port of the camera to open (for Stream input).
    \param output_file : ZED SDK verbose log file. Redirect the SDK verbose message to the file.
    \param opt_settings_path[optional] : Directory where the SDK looks for the SN<XXXX>.conf calibration file. The trailing separator is optional. If the file is not found there, the default settings directory is used instead and a warning is reported in the SDK log.
    \param opencv_calib_path[optional] : openCV calibration file.
    \return An error code giving information about the internal process. If \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" (0) is returned, the camera is ready to use. Every other code indicates an error and the program should be stopped.
    */
    INTERFACE_API int sl_one_open_camera_from_stream(int camera_id, struct SL_InitParametersOne* init_parameters, const char* ip, int stream_port, const char* output_file, const char* opt_settings_path, const char* opencv_calib_path);

    /**
    \brief Close an opened camera.
    \param camera_id : Id of the camera instance.
    */
    INTERFACE_API void sl_one_close_camera(int camera_id);

    /**
    \brief Returns the SL_InitParametersOne used.
    \param camera_id : Id of the camera instance.
    \return SL_InitParametersOne containing the parameters used to initialize the camera.
    \note It corresponds to the structure given as argument to the sl_one_open_camera() function.
    \note The returned buffer belongs to the caller: release it with \ref sl_free() when done.
    Not doing so leaks it.
    */
    INTERFACE_API struct SL_InitParametersOne* sl_one_get_init_parameters(int camera_id);

    /**
    \brief Lists all the connected devices with their associated information.
    \param device_list [Out] : The devices properties for each connected camera.
    \param nb_devices [Out] : The number of cameras connected, at most MAX_CAMERA_PLUGIN.
    \note This method lists all the cameras available and provides their serial number, models and other information.
    */
    INTERFACE_API void sl_one_get_device_list(struct SL_DeviceProperties device_list[MAX_CAMERA_PLUGIN], int* nb_devices);

    /**
    \brief List all the streaming devices with their associated information.
    \param streaming_device_list [Out] : The streaming properties for each connected camera.
    \param nb_devices [Out] : The number of cameras connected, at most MAX_CAMERA_PLUGIN.
    \warning This function takes around 2 seconds to make sure all network information has been captured.
    */
    INTERFACE_API void sl_one_get_streaming_device_list(struct SL_StreamingProperties streaming_device_list[MAX_CAMERA_PLUGIN], int* nb_devices);

    /**
    \brief Performs a hardware reset of the camera.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if everything went fine.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" otherwise.
    */
    INTERFACE_API int sl_one_reboot(void);

    /**
    \brief Grabs the latest images from the camera.
    \param camera_id : Id of the camera instance.
    \return An error code giving information about the internal process. \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the method succeeded.
    */
    INTERFACE_API int sl_one_grab(int camera_id);

    /**
    \brief Read the latest images and IMU from the camera and rectify the images.
    \param camera_id : Id of the camera instance.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" means that no problem was encountered.
    \note This method is meant to be called frequently in the main loop of your application.
    \note If no new frames is available until timeout is reached, it will return \ref SL_ERROR_CODE "SL_ERROR_CODE_CAMERA_NOT_DETECTED" since the camera has probably been disconnected.
    */
    INTERFACE_API int sl_one_read(int camera_id);

    /**
    \brief Retrieves an image texture from the ZED SDK in a human-viewable format.
    \param camera_id : Id of the camera instance.
    \param image_ptr : Pointer to the image texture.
    \param type : Image type (left RGB, left unrectified, etc). Only the left views apply. See \ref SL_VIEW.
    \param mem : Whether the image should be on CPU or GPU memory (\ref SL_MEM).
    \param width : Width of the texture in pixel. If set to 0, the camera resolution will be taken.
    \param height : Height of the texture in pixel. If set to 0, the camera resolution will be taken.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the retrieve succeeded.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if \p type is \ref SL_VIEW "SL_VIEW_LEFT_NV12_UNRECTIFIED" or \ref SL_VIEW "SL_VIEW_RIGHT_NV12_UNRECTIFIED".
    */
    INTERFACE_API int sl_one_retrieve_image(int camera_id, void* image_ptr, enum SL_VIEW type, enum SL_MEM mem, int width, int height);

    /**
    \brief Returns the SL_CameraOneInformation associated the camera.
    \param camera_id : Id of the camera instance.
    \param res_width : You can specify a size different from default image size to get the scaled camera information.
    \param res_height : You can specify a size different from default image size to get the scaled camera information.
    \return SL_CameraOneInformation containing the calibration parameters of the ZED, as well as serial number and firmware version.
    \note To ensure accurate calibration, it is possible to specify a custom resolution as a parameter when obtaining scaled information, as calibration parameters are resolution-dependent.
    \note The returned buffer belongs to the caller: release it with \ref sl_free() when done.
    Not doing so leaks it.
    */
    INTERFACE_API struct SL_CameraOneInformation* sl_one_get_camera_information(int camera_id, int res_width, int res_height);

    /**
    \brief Gets the Calibration Parameters.
    \param camera_id : id of the camera instance.
    \param raw_params : if true, returns Intrinsic parameters for original images (unrectified/distorted), else returns parameters for rectified/undistorted images.
    \return Structure containing Intrinsic parameters
    \note The returned buffer belongs to the caller: release it with \ref sl_free() when done.
    Not doing so leaks it.
    */
    INTERFACE_API struct SL_CameraParameters* sl_one_get_calibration_parameters(int camera_id, bool raw_params);

    /**
    \brief Gets the Sensors configuration.
    \param camera_id : id of the camera instance.
    \return Structure containing information about all the sensors available in the current device.
    \note The returned buffer belongs to the caller: release it with \ref sl_free() when done.
    Not doing so leaks it.
    */
    INTERFACE_API struct SL_SensorsConfiguration* sl_one_get_sensors_configuration(int camera_id);

    /**
    \brief Gets the IMU to camera transform matrix.
    \param camera_id : Id of the camera instance.
    \param translation : Translation between IMU frame and camera frame.
    \param rotation : Rotation between IMU frame and camera frame.
    */
    INTERFACE_API void sl_one_get_camera_imu_transform(int camera_id, struct SL_Vector3* translation, struct SL_Quaternion* rotation);

    /**
    \brief Gets the input type (see \ref SL_INPUT_TYPE).
    \param camera_id : id of the camera instance.
    \return The input type.
    */
    INTERFACE_API int sl_one_get_input_type(int camera_id);

    /**
    \brief Gets the ZED Serial Number.
    \param camera_id : id of the camera instance.
    \return The serial number of the camera.
    */
    INTERFACE_API int sl_one_get_zed_serial(int camera_id);

    /**
    \brief Gets the ZED camera current firmware version.
    \param camera_id : Id of the camera instance.
    \return The firmware of the camera.
    */
    INTERFACE_API int sl_one_get_camera_firmware(int camera_id);

    /**
    \brief Gets the sensor module current firmware version.
    \param camera_id : Id of the camera instance.
    \return The firmware version of the sensor module, 0 if no sensors are available.
    */
    INTERFACE_API int sl_one_get_sensors_firmware(int camera_id);

    /**
    \brief Gets the ZED Camera model (see \ref SL_MODEL).
    \param camera_id : id of the camera instance.
    \return The ZED Camera model.
    */
    INTERFACE_API int sl_one_get_camera_model(int camera_id);

    /**
    \brief Returns the camera FPS.
    \param camera_id : Id of the camera instance.
    \return The frame rate the camera was opened with.
    \note See sl_one_get_current_fps() for the measured frame rate.
    */
    INTERFACE_API float sl_one_get_camera_fps(int camera_id);

    /**
    \brief Returns the width of the current image.
    \param camera_id : Id of the camera instance.
    \return Width of the image.
    */
    INTERFACE_API int sl_one_get_width(int camera_id);

    /**
    \brief Returns the height of the current image.
    \param camera_id : Id of the camera instance.
    \return Height of the image.
    */
    INTERFACE_API int sl_one_get_height(int camera_id);

    /**
    \brief Gets \ref SL_SensorsData (IMU, magnetometer, barometer) at a specific time reference.
    \param camera_id : Id of the camera instance.
    \param data : The \ref SL_SensorsData variable to store the data.
    \param time_reference : Defines the reference from which you want the data to be expressed.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if sensors data have been extracted.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SENSORS_NOT_AVAILABLE" if the camera has no sensors.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if \p time_reference is not valid.
    */
    INTERFACE_API int sl_one_get_sensors_data(int camera_id, struct SL_SensorsData* data, enum SL_TIME_REFERENCE time_reference);

    /**
    \brief Retrieves the size of the imu batch array. Needs to be called before sl_one_get_sensors_data_batch().
    \param camera_id : Id of the camera instance.
    \param count [Out] : The number of sensors data available in the batch.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if sensors data have been extracted.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SENSORS_NOT_AVAILABLE" if the camera has no sensors.
    */
    INTERFACE_API int sl_one_get_sensors_data_batch_count(int camera_id, int* count);

    /**
    \brief Retrieves all SL_SensorsData associated to most recent grabbed frame in the specified \ref SL_COORDINATE_SYSTEM of SL_InitParametersOne.
    \param camera_id : Id of the camera instance.
    \param data [Out] : Receives a newly allocated array of that many SL_SensorsData.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if sensors data have been extracted.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" if sl_one_get_sensors_data_batch_count() was not called first.
    \note sl_one_get_sensors_data_batch_count() must be called first: it fills the batch and reports how many elements this call will return.
    \note The array belongs to the caller: release it with \ref sl_free().
    \note It is set to NULL when the batch is empty.
    */
    INTERFACE_API int sl_one_get_sensors_data_batch(int camera_id, struct SL_SensorsData** data);

    /**
    \brief Gets the rotation given by the IMU.
    \param camera_id : id of the camera instance.
    \param quat [Out] : Rotation from the IMU.
    \param time_reference : time reference.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if sensors data have been extracted.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SENSORS_NOT_AVAILABLE" if the camera has no sensors.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if \p time_reference is not valid.
    */
    INTERFACE_API int sl_one_get_imu_orientation(int camera_id, struct SL_Quaternion* quat, enum SL_TIME_REFERENCE time_reference);

    /**
    \brief Test if the video setting is supported by the camera
    \param camera_id : Id of the camera instance.
    \param setting : The video setting to test
    \return true if the \ref SL_VIDEO_SETTINGS is supported by the camera, false otherwise
    */
    INTERFACE_API bool sl_one_is_camera_setting_supported(int camera_id, enum SL_VIDEO_SETTINGS setting);

    /**
    \brief Sets the value of the requested \ref SL_VIDEO_SETTINGS "camera setting" (gain, brightness, hue, exposure, etc.).
    \param camera_id : Id of the camera instance.
    \param mode : The setting to be set.
    \param value : The value to set.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the camera applied the setting.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if the setting does not exist on this camera model or if
    the value is out of range. Use \ref sl_one_is_camera_setting_supported() to know what is accepted.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_CALL" if the input is an SVO file (video settings are part of the
    recorded images and cannot be changed during playback).
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_CAMERA_NOT_INITIALIZED" if the camera is no longer available (disconnected, stream closed).
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" if the camera refused the setting.
    \note The function works only if the camera is open in LIVE or STREAM mode.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_set_camera_settings(int camera_id, enum SL_VIDEO_SETTINGS mode, int value);

    /**
    \brief Sets the range values of the requested \ref SL_VIDEO_SETTINGS "camera setting" (gain, brightness, hue, exposure, etc.).
    \param camera_id : Id of the camera instance.
    \param mode : The setting to be set.
    \param min : The min value to set.
    \param max : The max value to set.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the camera applied the range.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if the setting is not one of the three below, if it is not
    available on this camera model, or if \p min is greater than \p max.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_CALL" if the input is an SVO file.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_CAMERA_NOT_INITIALIZED" if the camera is no longer available (disconnected, stream closed).
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" if the camera refused the range.
    \note Works for the following settings:
    \ref SL_VIDEO_SETTINGS SL_VIDEO_SETTINGS_AUTO_EXPOSURE_TIME_RANGE
    \ref SL_VIDEO_SETTINGS SL_VIDEO_SETTINGS_AUTO_ANALOG_GAIN_RANGE
    \ref SL_VIDEO_SETTINGS SL_VIDEO_SETTINGS_AUTO_DIGITAL_GAIN_RANGE
    \note The function works only if the camera is open in LIVE or STREAM mode.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_set_camera_settings_min_max(int camera_id, enum SL_VIDEO_SETTINGS mode, int min, int max);

    /**
    \brief Sets the region of interest for automatic exposure/gain computation
    \param camera_id : Id of the camera instance.
    \param roi : \ref SL_Rect that defines the target to be applied for AEC/AGC computation. Must be given according to camera resolution.
    \param reset : Cancel the manual ROI and reset it to the full image.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the camera applied the region.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if \p roi does not fit in the current image resolution.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_CALL" if the input is an SVO file.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_CAMERA_NOT_INITIALIZED" if the camera is no longer available (disconnected, stream closed).
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" if the camera refused the region.
    \note The function works only if the camera is open in LIVE or STREAM mode.
    \note A ROI larger than the image, or smaller than the minimum size the camera accepts, is rejected and the previously set ROI stays in use.
    \note Check this function's return code to know whether the ROI was applied: sl_one_get_roi_for_aec_agc() reports the still-active ROI with
    \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" and so cannot confirm it.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_set_roi_for_aec_agc(int camera_id, struct SL_Rect* roi, bool reset);

    /**
    \brief Applies a color correction matrix (\ref SL_VIDEO_SETTINGS "SL_VIDEO_SETTINGS_COLOR_CORRECTION_MATRIX").
    \param camera_id : Id of the camera instance.
    \param mode : Must be set at \ref SL_VIDEO_SETTINGS "SL_VIDEO_SETTINGS_COLOR_CORRECTION_MATRIX".
    \param matrix : The color correction matrix to apply, in row-major order.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the camera applied the matrix.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_PARAMETERS" if \p mode is not \ref SL_VIDEO_SETTINGS
    "SL_VIDEO_SETTINGS_COLOR_CORRECTION_MATRIX", if \p matrix is NULL or if the camera does not support it.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_INVALID_FUNCTION_CALL" if the input is an SVO file.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_CAMERA_NOT_INITIALIZED" if the camera is no longer available (disconnected, stream closed).
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" if the camera refused the matrix.
    \note The color correction matrix converts the sensor RGB values of each pixel to linear sRGB, before gamma correction: each row gives
    one output channel (red, green, blue) as a weighted sum of the sensor red, green and blue values.
    \note A matrix set with this function replaces the color correction of the camera until it is brought back with sl_one_set_camera_settings() and
    \ref SL_VIDEO_SETTINGS_VALUE_AUTO.
    \note Use it to apply a matrix computed for your camera and lighting, for example from images of a color chart.

    \code
    // Apply a color correction matrix computed for this camera
    struct SL_Matrix3f matrix = {{1.8f, -0.5f, -0.3f,
                                 -0.2f,  1.6f, -0.4f,
                                  0.0f, -0.6f,  1.6f}};
    sl_one_set_camera_settings_color_matrix(camera_id, SL_VIDEO_SETTINGS_COLOR_CORRECTION_MATRIX, &matrix);

    // Go back to the color correction of the camera
    sl_one_set_camera_settings(camera_id, SL_VIDEO_SETTINGS_COLOR_CORRECTION_MATRIX, SL_VIDEO_SETTINGS_VALUE_AUTO);
    \endcode

    \note Works only if the camera is open in LIVE or STREAM mode on a non-HDR GMSL camera (e.g. ZED X One GS).
    \note Over a stream, the matrix is applied by the sending camera.
    \note While a matrix set with this function is in use, \ref SL_VIDEO_SETTINGS "SL_VIDEO_SETTINGS_SATURATION" has no effect.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_set_camera_settings_color_matrix(int camera_id, enum SL_VIDEO_SETTINGS mode, struct SL_Matrix3f* matrix);

    /**
    \brief Returns the current value of the requested \ref SL_VIDEO_SETTINGS "camera setting" (gain, brightness, hue, exposure, etc.).
    \param camera_id : Id of the camera instance.
    \param mode : Setting to be retrieved (see \ref SL_VIDEO_SETTINGS).
    \param value : The requested setting value.
    \return \ref SL_ERROR_CODE to indicate if the function was successful. If successful, setting will be filled with the corresponding value.
    \note The function works only if the camera is open in LIVE or STREAM mode.
    \note Settings are not exported in the SVO file format.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_get_camera_settings(int camera_id, enum SL_VIDEO_SETTINGS mode, int* value);

    /**
    \brief Returns the current range of the requested \ref SL_VIDEO_SETTINGS "camera setting" (setting with range value).
    \param camera_id : Id of the camera instance.
    \param mode : Setting to be retrieved (see \ref SL_VIDEO_SETTINGS).
    \param minvalue : The current min value of the setting.
    \param maxvalue : The current max value of the setting.
    \return \ref SL_ERROR_CODE to indicate if the function was successful. If successful, setting will be filled with the corresponding value.
    \note The function works only if the camera is open in LIVE or STREAM mode.
    \note Settings are not exported in the SVO file format.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_get_camera_settings_min_max(int camera_id, enum SL_VIDEO_SETTINGS mode, int* minvalue, int* maxvalue);

    /**
    \brief Gets the region of interest for automatic exposure/gain computation.
    \param camera_id : Id of the camera instance.
    \param roi [Out] : Region of interest.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" if the ROI could be read. Other \ref SL_ERROR_CODE otherwise.
    \note The function works only if the camera is open in LIVE or STREAM mode.
    \note Settings are not exported in the SVO file format.
    \note The ROI reported is the one currently used by AEC/AGC, which is the last one accepted, not necessarily the last one requested.
    \note A rejected sl_one_set_roi_for_aec_agc() leaves the previous ROI in use, and this function then returns that ROI with \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS".
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_get_roi_for_aec_agc(int camera_id, struct SL_Rect* roi);

    /**
    \brief Creates a file for recording the ZED's output into a .SVO video.
    \param camera_id : Id of the camera instance.
    \param filename : Filename of the SVO file.
    \param compression_mode : Compression mode. It can be one for the \ref SL_SVO_COMPRESSION_MODE enum.
    \param bitrate : overrides default bitrate of the SVO file, in KBits/s. Only works if \ref SL_SVO_COMPRESSION_MODE is H264 or H265.
    \param target_fps : Defines the target framerate for the recording module.
    \param transcode : In case of streaming input, if set to false, it will avoid decoding/re-encoding and convert directly streaming input to a SVO file.
    This saves a encoding session and can be especially useful on NVIDIA Geforce cards where the number of encoding session is limited.
    \param encryption_key : An optional 256-bytes array to encrypt the SVO file. If the array is not
    empty, the generated SVO file will be encrypted and will require the same key to be read.
    \param encoding_preset : Encoding preset for the hardware encoder.
    \return An \ref SL_ERROR_CODE that defines if SVO file was successfully created and can be filled with images.
    \note An SVO is Stereolabs' own format designed for the ZED. It holds the video feed with timestamps as well as info about the camera used to record it.
    */
    INTERFACE_API int sl_one_enable_recording(int camera_id, const char* filename, enum SL_SVO_COMPRESSION_MODE compression_mode, unsigned int bitrate, int target_fps, bool transcode,
        unsigned char encryption_key[256], enum SL_SVO_ENCODING_PRESET encoding_preset);

    /**
    \brief Creates a file for recording the ZED's output, accepting the full \ref SL_RecordingParameters structure.
    \param camera_id : Id of the camera instance.
    \param recording_parameters : A structure containing all the recording parameters.
    \return An \ref SL_ERROR_CODE that defines if the SVO file was successfully created.
    \note Supports all recording options including encryption and encoding preset.
    */
    INTERFACE_API int sl_one_enable_recording_from_params(int camera_id, struct SL_RecordingParameters* recording_parameters);

    /**
    \brief Get the recording information.
    \param camera_id : Id of the camera instance.
    \return The recording state structure. For more details, see \ref SL_RecordingStatus.
    \note The returned buffer belongs to the caller: release it with \ref sl_free() when done.
    Not doing so leaks it.
    */
    INTERFACE_API struct SL_RecordingStatus* sl_one_get_recording_status(int camera_id);

    /**
    \brief Disables the recording initiated by \ref sl_one_enable_recording() and closes the generated file.
    \param camera_id : Id of the camera instance.
    */
    INTERFACE_API void sl_one_disable_recording(int camera_id);

    /**
    \brief Pauses or resumes the recording.
    \param camera_id : Id of the camera instance.
    \param status : If true, the recording is paused. If false, the recording is resumed.
    */
    INTERFACE_API void sl_one_pause_recording(int camera_id, bool status);

    /**
    \brief Ingests SL_SVOData in a SVO file.
    \param camera_id : Id of the camera instance.
    \param data : Data to ingest in the SVO file.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" in case of success, \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" otherwise.
    \note The method works only if the camera is recording.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_ingest_data_into_svo(int camera_id, struct SL_SVOData* data);

    /**
    \brief Gets the size of data available for a given key.
    \param camera_id : Id of the camera instance.
    \param key : The key of the SVOData that is going to be retrieved.
    \param ts_begin : The beginning of the range.
    \param ts_end : The end of the range.
    \return The number of data available for this key.
    \note Must be called before sl_one_retrieve_svo_data() to initialize the array at the correct size.
    \note The method will always return -1 if not in SVO mode.
    */
    INTERFACE_API int sl_one_get_svo_data_size(int camera_id, char key[128], unsigned long long ts_begin, unsigned long long ts_end);

    /**
    \brief Retrieves SVOData from an SVO file.
    \param camera_id : Id of the camera instance.
    \param key : Unused: the key is the one given to the last sl_one_get_svo_data_size() call.
    \param nb_data : Size of the array of data.
    \param data : The array to be filled with one newly allocated SL_SVOData per entry.
    \param ts_begin : Unused: the range is the one given to the last sl_one_get_svo_data_size() call.
    \param ts_end : Unused: the range is the one given to the last sl_one_get_svo_data_size() call.
    \return \ref SL_ERROR_CODE "SL_ERROR_CODE_SUCCESS" in case of success, \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" otherwise.
    \note The user is responsible for correctly allocating the size of the data array using sl_one_get_svo_data_size().
    \note The method will return \ref SL_ERROR_CODE "SL_ERROR_CODE_FAILURE" if not in SVO mode.
    \note Each entry, and its SL_SVOData::key and SL_SVOData::content, belongs to the caller: release them with \ref sl_free().
    \warning You need to call sl_one_get_svo_data_size() before calling this method: it selects the key and the range of the data retrieved.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_retrieve_svo_data(int camera_id, char* key, int nb_data, struct SL_SVOData** data, unsigned long long ts_begin, unsigned long long ts_end);

    /**
    \brief Gets the number of external channels that can be retrieved from the SVO file.
    \param camera_id : Id of the camera instance.
    \return the number of keys available.
    \note The method will return 0 if not in SVO mode.
    */
    INTERFACE_API int sl_one_get_svo_data_keys_size(int camera_id);

    /**
    \brief Gets the external channels that can be retrieved from the SVO file.
    \param camera_id : Id of the camera instance.
    \param nb_keys : number of keys.
    \param keys [Out] : List of available keys.
    \note The user is responsible for correctly allocating the size of the keys array using sl_one_get_svo_data_keys_size().
    \note The method will not fill the keys array if not in SVO mode.
    \note Each string belongs to the caller: release it with \ref sl_free().
    */
    INTERFACE_API void sl_one_get_svo_data_keys(int camera_id, int nb_keys, char** keys);

    /**
    \brief Sets the playback cursor to the desired frame number in the SVO file.
    \param camera_id : Id of the camera instance.
    \param position : The position of the desired frame to be decoded.
    \return \ref SL_ERROR_CODE to indicate if the method was successful.
    \note This function allows you to move around within a played-back SVO file. After calling, the next call to sl_one_grab() will read the provided position.
    */
    INTERFACE_API enum SL_ERROR_CODE sl_one_set_svo_position(int camera_id, int position);

    /**
    \brief Returns the current playback position in the SVO file.
    \param camera_id : Id of the camera instance.
    \return The current frame position in the SVO file. Returns -1 if the SDK is not reading an SVO.
    */
    INTERFACE_API int sl_one_get_svo_position(int camera_id);

    /**
    \brief Retrieves the frame index within the SVO file corresponding to the provided timestamp.
    \param camera_id : Id of the camera instance.
    \param timestamp : The target timestamp for which the frame index is to be determined.
    \return The frame index within the SVO file that aligns with the given timestamp.
    \return -1 only when the input is not an SVO file or none of its frames can be read.
    \note When no frame carries the timestamp exactly, the closest frame at or before it is returned, never the frame after it.
    \note A timestamp outside the range the SVO covers gives its first or its last frame rather than an error.
    */
    INTERFACE_API int sl_one_get_svo_position_at_timestamp(int camera_id, unsigned long long timestamp);

    /**
    \brief Returns the number of frames in the SVO file.
    \param camera_id : Id of the camera instance.
    \return The total number of frames in the SVO file. -1 if the SDK is not reading a SVO.
    */
    INTERFACE_API int sl_one_get_svo_number_of_frames(int camera_id);

    /**
    \brief Returns the current FPS.
    \param camera_id : Id of the camera instance.
    \return The current frame rate.
    */
    INTERFACE_API float sl_one_get_current_fps(int camera_id);

    /**
    \brief Gets the number of frames dropped since sl_one_grab() was called for the first time.
    \note A dropped frame is a frame that never made it to sl_one_grab(): when two frames are available, the older one is dropped to keep the latency low.
    \param camera_id : Id of the camera instance.
    \return The number of frames dropped since the first sl_one_grab() call.
    */
    INTERFACE_API unsigned int sl_one_get_frame_dropped_count(int camera_id);

    /**
    \brief Get the timestamp at the time the frame has been extracted from the camera.
    \param camera_id : Id of the camera instance.
    \return The camera timestamp.
    \note It should be called after a sl_one_grab().
    */
    INTERFACE_API unsigned long long sl_one_get_image_timestamp(int camera_id);

    /**
    \brief Get the current timestamp at the time the function is called.
    \param camera_id : Id of the camera instance.
    \return The current timestamp.
    \note Can be compared to the camera timestamp for synchronization.
    */
    INTERFACE_API unsigned long long sl_one_get_current_timestamp(int camera_id);

    /**
    \brief Get a timestamp at the given time reference.
    \param camera_id : Id of the camera instance.
    \param time_reference : The desired \ref SL_TIME_REFERENCE.
    \return The timestamp, or 0 if the requested reference is not available on this input.
    \note It should be called after a sl_one_grab() when using \ref SL_TIME_REFERENCE_IMAGE or
    \ref SL_TIME_REFERENCE_IMAGE_CENTER_OF_EXPOSURE.
    \note The clock source is process-wide: it is set with sl_set_timestamp_clock() for stereo and monocular cameras alike.
    */
    INTERFACE_API unsigned long long sl_one_get_timestamp(int camera_id, enum SL_TIME_REFERENCE time_reference);

    /**
    \brief Creates a streaming pipeline.
    \param camera_id : Id of the camera instance.
    \param codec : defines the codec used for streaming (see \ref SL_STREAMING_CODEC).
    \param bitrate : defines the streaming bitrate in Kbits/s.
    \param port : Defines the port used for streaming.
    \param gop_size : Defines the gop size in number of frames.
    \param adaptative_bitrate : Enable/disable adaptive bitrate.
    \param chunk_size : Defines a single chunk size.
    \param target_framerate : Defines the target framerate for the streaming output.
    \return An \ref SL_ERROR_CODE that defines if the stream was started.
    \note Available range for <b>bitrate</b>: [1000 - 60000]
    */
    INTERFACE_API int sl_one_enable_streaming(int camera_id, enum SL_STREAMING_CODEC codec, unsigned int bitrate, unsigned short port, int gop_size, int adaptative_bitrate, int chunk_size, int target_framerate);

    /**
    \brief Disables the streaming initiated by \ref sl_one_enable_streaming().
    \param camera_id : Id of the camera instance.
    */
    INTERFACE_API void sl_one_disable_streaming(int camera_id);

    /**
    \brief Tells if the streaming is running.
    \param camera_id : Id of the camera instance.
    \return Is the streaming running successfully.
    */
    INTERFACE_API int sl_one_is_streaming_enabled(int camera_id);

    /**
    \brief Returns the \ref SL_StreamingParameters used.
    \param camera_id : Id of the camera instance.
    \return \ref SL_StreamingParameters containing the parameters used for streaming initialization.
    \note It corresponds to the parameters given as arguments to the \ref sl_one_enable_streaming() function.
    \note The returned buffer belongs to the caller: release it with \ref sl_free() when done.
    Not doing so leaks it.
    */
    INTERFACE_API struct SL_StreamingParameters* sl_one_get_streaming_parameters(int camera_id);

    /**
    \brief Polls a single encoded H264/H265 packet from one of the Camera's encoded sources (receiving / sending / recording).
    \param camera_id : Id of the camera instance.
    \param source : Which encoded source to read from.
    \param out_packet : Filled on success.
    \return SL_ERROR_CODE_SUCCESS on success.
    \return SL_ERROR_CODE_INVALID_FUNCTION_CALL if the requested source is not active (e.g. RECEIVING but the camera is not opened from a stream, or RECORDING but the recording compression mode is LOSSLESS).
    \return SL_ERROR_CODE_FAILURE if the source is active but no new packet is available yet (pre-IDR sync, dropped frame).
    \return SL_ERROR_CODE_CAMERA_NOT_INITIALIZED if \ref sl_one_open_camera() has not been called.
    \note Call after a successful \ref sl_one_grab(), same pattern as \ref sl_one_retrieve_image().
    \note The tap silently drops packets until it sees the first natural IDR for the requested source, so the first packet returned is always a keyframe.
    \note The byte stream from that point on is self-contained (SPS/PPS, and VPS for HEVC, are inlined in front of every IDR).
    \note \ref SL_EncodedStreamPacket::data is SDK-owned and remains valid until the next call to this function on the same source, or until the camera is closed.
    */
    INTERFACE_API int sl_one_retrieve_encoded_stream_packet(int camera_id, enum SL_ENCODED_STREAM_SOURCE source, struct SL_EncodedStreamPacket* out_packet);

    /**
    \brief Returns one \ref SL_EncodedStreamInfo entry per encoded source (always SL_ENCODED_STREAM_SOURCE_COUNT entries, in source-enum order).
    \param camera_id : Id of the camera instance.
    \param out_infos : Buffer of at least SL_ENCODED_STREAM_SOURCE_COUNT entries, filled in order RECEIVING, SENDING, RECORDING.
    \note Use the \ref SL_EncodedStreamInfo::active flag to know which sources are producing packets right now.
    */
    INTERFACE_API void sl_one_get_encoded_streams_info(int camera_id, struct SL_EncodedStreamInfo out_infos[SL_ENCODED_STREAM_SOURCE_COUNT]);

#ifdef __cplusplus
}
#endif

#endif
