#pragma once

#ifndef MSG_DEFS_HPP
#define MSG_DEFS_HPP

#include <algorithm>
#include <cstring>
#include <cstddef>
#include <string.h>
#include <string_view>
#include <inttypes.h>
#include <stdint.h>

#include "digiview_commons/public_enums.hpp"

static constexpr uint32_t PARAMCOUNT            = 72;
static constexpr uint32_t VERSION               = 0x00;
static constexpr float    U16_MAX_F             = 65535.0f;
static constexpr float    S16_MAX_F             = 32767.0f;

static constexpr uint8_t  CAP_FLAG_SINGLE_IMAGE = 0x01;
static constexpr uint8_t  CAP_FLAG_VIDEO        = 0x02;

static constexpr int32_t  CAM_TARGETING_CROP_CAMERA_NO_CHANGE = -2;
static constexpr int32_t  CAM_TARGETING_CROP_CAMERA_AUTOMATIC = 0;
static constexpr uint32_t CAM_TARGETING_CROP_CAMERA_MAGIC = 0x43524F50U;

static constexpr uint32_t STREAM_NAME_SIZE      = 16;

inline std::string_view stream_name_view(const char *stream_name) {
    const char *const stream_name_end =
        std::find(stream_name, stream_name + STREAM_NAME_SIZE, '\0');
    return {
        stream_name,
        static_cast<size_t>(stream_name_end - stream_name)
    };
}

inline std::string_view stream_name_source_view(const char *stream_name) {
    return stream_name == nullptr ? std::string_view{} : std::string_view(stream_name);
}

template <size_t N>
inline std::string_view stream_name_source_view(const char (&stream_name)[N]) {
    const char *const stream_name_end =
        std::find(stream_name, stream_name + N, '\0');
    return {
        stream_name,
        static_cast<size_t>(stream_name_end - stream_name)
    };
}

inline void copy_stream_name_field(uint8_t *dst, std::string_view stream_name) {
    memset(dst, 0, STREAM_NAME_SIZE);
    memcpy(dst, stream_name.data(), std::min(stream_name.size(), static_cast<size_t>(STREAM_NAME_SIZE)));
}


template <typename EnumType>
inline uint8_t enum_to_u8(EnumType value) {
    return static_cast<uint8_t>(value);
}

template <typename EnumType>
inline EnumType u8_to_enum(uint8_t value) {
    return static_cast<EnumType>(value);
}

static_assert(sizeof(app_status) == sizeof(uint8_t), "app_status must stay uint8_t-sized");
static_assert(sizeof(View::TargetingMode) == sizeof(uint8_t), "View::TargetingMode must stay uint8_t-sized");
static_assert(sizeof(single_target_tracker_command) == sizeof(uint8_t), "single_target_tracker_command must stay uint8_t-sized");
static_assert(sizeof(single_target_tracking_status) == sizeof(uint8_t), "single_target_tracking_status must stay uint8_t-sized");
static_assert(sizeof(calibration_command) == sizeof(uint8_t), "calibration_command must stay uint8_t-sized");
static_assert(sizeof(calibration_status) == sizeof(uint8_t), "calibration_status must stay uint8_t-sized");

/*
------------------------------------------------------------------------------------------------------------------------
    TYPES

    There is one enumeration for each parameter type and one for each message type.
------------------------------------------------------------------------------------------------------------------------
*/

enum PARAM_TYPE : uint8_t {
    SYSTEM_STATUS,
    AI,
    MODEL,
    VIDEO_OUTPUT,
    CAPTURE,
    DETECTION,
    TRACKED_DETECTION,
    LENS,
    CAM_EULER,
    CAM_ZOOM,
    CAM_STABILIZE_FLAGS,
    CAM_CONTROL_MODE,
    CAM_TARGETING = 13, // Value 12 is retired.
    CAM_OPTICS_AND_CONTROL,
    CAM_OFFSET,
    SENSOR,
    CAM_DEPTH_ESTIMATION,
    SINGLE_TARGET_TRACKING,
    CALIBRATION,
    NAVIGATION,
    VIEW_CROP_CAMERA,
    CENTER_TARGET,
};

static_assert(CAM_TARGETING == 13, "CAM_TARGETING wire value changed");
static_assert(CAM_OPTICS_AND_CONTROL == 14, "CAM_OPTICS_AND_CONTROL wire value changed");
static_assert(NAVIGATION == 20, "NAVIGATION wire value changed");
static_assert(VIEW_CROP_CAMERA == 21, "VIEW_CROP_CAMERA wire value changed");

enum MESSAGE_TYPE : uint8_t {
    EMPTY,
    GET_PARAMETERS,
    SET_PARAMETERS,
    CURRENT_PARAMETERS,
    ACKNOWLEDGEMENT,
    CHECKSUM_ERROR,
    DATA_ERROR,
    FORBIDDEN,
    UNKNOWN,
    DEBUG,
    QUIT = 255,
};

/*
------------------------------------------------------------------------------------------------------------------------
    STRUCTS

    One struct for the base message, and one for each parameter type. There is also a convenience struct for bounding
    boxes.
------------------------------------------------------------------------------------------------------------------------
*/
struct message {
    uint64_t timestamp;
    uint8_t  version;
    uint8_t  message_type;
    uint8_t  param_type;
    uint32_t interval_ms;
    uint8_t  data[PARAMCOUNT];
    uint8_t  checksum;
};

struct bounding_box {
    uint16_t x, y, w, h;
};

struct system_status_parameters {
    app_status status;
    uint8_t error;
    float   jetson_temp;
};

struct ai_parameters {
    bool     run_ai;
    char     scan_model_name[16];
};

struct model_parameters {
    char model_name[16];
};

struct video_output_parameters {
    char         stream_name[STREAM_NAME_SIZE];
    uint16_t     width;
    uint16_t     height;
    uint8_t      fps;
    uint8_t      layout_mode;
    uint8_t      detection_overlay_mode;
    uint8_t      num_user_views;
    bounding_box views[4];
    bounding_box detection_overlay_box;
    uint16_t     single_detection_size;
    uint8_t      num_cameras;
};

struct capture_parameters {
    char     stream_name[STREAM_NAME_SIZE];
    bool     cap_single_image;
    bool     record_video;
    uint16_t images_captured;
    uint16_t videos_captured;
};

struct view_crop_camera_parameters {
    char stream_name[STREAM_NAME_SIZE];
    uint8_t view_id;
    int8_t camera_id; // 0 = automatic, 1.. = explicit physical camera
};

struct detection_parameters {
    uint8_t  mode;
    uint8_t  sorting_mode;
    float    scan_confidence_threshold;
    float    scan_box_overlap;
    uint8_t  creation_score_scale;
    uint8_t  bonus_detection_scale;
    uint8_t  bonus_redetection_scale;
    uint8_t  missed_detection_penalty;
    uint8_t  missed_redetection_penalty;
};

struct tracked_detection_parameters {
    uint8_t index;
    uint8_t score;
    uint8_t total_detections;
    int16_t type;
    float   moss_global_yaw;
    float   moss_global_pitch;
    float   moss_relative_yaw;
    float   moss_relative_pitch;
    float   autopilot_global_yaw;
    float   autopilot_global_pitch;
    float   autopilot_relative_yaw;
    float   autopilot_relative_pitch;
    float   latitude;
    float   longitude;
    float   altitude;
    float   distance;
    float   width;
    float   height;

    // Appended field (v0 payload extension): stable tracker id for this detection.
    // Older senders may leave this at 0.
    uint16_t track_id;

    // Appended tail field: publish timestamp for this detection in microseconds.
    uint64_t publish_timestamp_us;

    // Appended tail field: displayed AI-view slot id.
    // Wire value 0 means unavailable/legacy sender. Otherwise wire value is view_id + 1.
    uint8_t view_id = UINT8_MAX;
};

struct cam_targeting_parameters {
    char    stream_name[STREAM_NAME_SIZE];
    uint8_t cam_id;
    View::TargetingMode targeting_mode;
    bool    euler_delta;
    float   yaw;
    float   pitch;
    float   roll;
    uint8_t stabilize_flags; ///< View::Stabilization mode; UNSET preserves the current mode.
    float   x_offset;
    float   y_offset;
    float   target_latitude;
    float   target_longitude;
    float   target_altitude;
    // Appended field (v0 payload extension): direct tracker identity for DETECTION mode.
    // 0 means unavailable or "use view_id".
    uint16_t track_id = 0;

    // Appended tail field: locked displayed AI-view slot id for DETECTION mode.
    // This is the returned overlay/view identity, not the dense tracker track_id.
    // -1 means no detection lock.
    int16_t view_id = -1;

    // Appended tail field: request DigiView to lock the current target.
    bool lock_target = false;

    // Appended tail field: source camera for this view crop.
    // -2 = no change, 0 = automatic, 1.. = explicit physical camera.
    int32_t crop_camera = CAM_TARGETING_CROP_CAMERA_NO_CHANGE;
};

struct cam_optics_and_control_parameters {
    char    stream_name[STREAM_NAME_SIZE];
    uint8_t cam_id;
    int8_t  zoom;
    float   fov;
};

struct cam_offset_parameters {
    char    stream_name[STREAM_NAME_SIZE];
    uint8_t cam_id;
    float   x;
    float   y;
    float   yaw_global;
    float   pitch_global;
    float   yaw_rel;
    float   pitch_rel;
};

struct sensor_parameters {
    uint32_t min_exposure;
    uint32_t max_exposure;
    uint32_t min_gain;
    uint32_t max_gain;
    float target_brightness;
    // Physical camera selector: 1..num_cameras.
    uint8_t camera_id;
};

struct cam_depth_estimation_parameters {
    char    stream_name[STREAM_NAME_SIZE];
    uint8_t cam_id;
    uint8_t depth_estimation_mode;
    float   depth;
};

struct single_target_tracking_parameters {
    single_target_tracker_command command;
    char    stream_name[STREAM_NAME_SIZE];
    uint8_t cam_id;
    float   x_offset;
    float   y_offset;
    uint8_t detection_id;
    uint16_t zoom_level;
    float confidence;
    float moss_global_yaw;
    float moss_global_pitch;
    float moss_relative_yaw;
    float moss_relative_pitch;
    float autopilot_global_yaw;
    float autopilot_global_pitch;
    float autopilot_relative_yaw;
    float autopilot_relative_pitch;

    // Appended tail field: publish timestamp for this STT output in microseconds.
    uint64_t publish_timestamp_us;

    // Appended tail field: runtime STT status for GET/current output semantics.
    single_target_tracking_status status = single_target_tracking_status::OFF;

    // Appended tail field: request DigiView to lock the current target.
    bool lock_target = false;
};

// Switch button center target mode
struct center_target_parameters {
    uint8_t mode = 0;
};

struct calibration_parameters {
    uint8_t cam_id;
    calibration_command calib_command;
    calibration_status calib_status;
    uint8_t completed_face_mask;
    uint8_t mag_progress_percent;
};

struct navigation_parameters {
    float altitude;
    float visual_lat;
    float visual_lon;
    float next_waypoint_target_yaw;
    float next_waypoint_target_pitch;
    float next_waypoint_target_roll;
    float visual_vel_x;
    float visual_vel_y;
    float visual_vel_z;
    float desired_thrust;
    uint8_t position_quality;
};

struct debug_parameters {
    int32_t param1;
    int32_t param2;
    int32_t param3;
    int32_t param4;
    int32_t param5;
    int32_t param6;
    int32_t param7;
    int32_t param8;
};

/*
------------------------------------------------------------------------------------------------------------------------
    SERIALIZATION

    Used when sending/receiving messages over the network.
------------------------------------------------------------------------------------------------------------------------
*/
inline char *serialize_message(const message &msg) {
    char *buffer = new char[sizeof(msg)];
    memcpy(buffer, &msg, sizeof(msg));
    return buffer;
}

inline message deserialize_message(char *buffer) {
    message msg;
    memcpy(&msg, buffer, sizeof(msg));
    return msg;
}

/*
------------------------------------------------------------------------------------------------------------------------
    PACKING FUNCTIONS
    
    For each parameter type there is one pack function.
------------------------------------------------------------------------------------------------------------------------
*/
inline void pack_system_status_parameters(message &msg, app_status status, uint8_t error, float jetson_temp) {
    msg.param_type = SYSTEM_STATUS;
    uint16_t offset = 0;
    int32_t mrad;
    uint8_t status_wire = enum_to_u8(status);
    memcpy((void *)&msg.data[offset], &status_wire, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &error, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    mrad = static_cast<int32_t>(jetson_temp * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
}

inline void pack_ai_parameters(message &msg, bool run_ai, const char *scan_model_name) {
    msg.param_type = AI;
    uint8_t offset = 0;
    memcpy((void *)&msg.data[offset], &run_ai, sizeof(bool));
    offset += sizeof(bool);
    memcpy((void *)&msg.data[offset], scan_model_name, 16);
}

inline void pack_model_parameters(message &msg, const char *model_name) {
    msg.param_type = MODEL;
    memcpy((void *)&msg.data[0], model_name, 16);
}

template <typename StreamName>
inline void pack_video_output_parameters(
    message &msg, StreamName &&stream_name, uint16_t width, uint16_t height, uint8_t fps, uint8_t layout_mode, uint8_t detection_overlay_mode,
    uint8_t num_user_views = 0, bounding_box *views = nullptr, bounding_box detection_overlay_box = {},
    uint16_t single_detection_size = 0, uint8_t num_cameras = 0) {

    msg.param_type = VIDEO_OUTPUT;
    uint16_t offset = 0;
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &width, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&msg.data[offset], &height, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&msg.data[offset], &fps, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &layout_mode, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &detection_overlay_mode, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &num_user_views, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    if (views != nullptr) {
        if (num_user_views > 4) num_user_views = 4;
        for (uint8_t i = 0; i < num_user_views; i++) {
            memcpy((void *)&msg.data[offset], &views[i].x, sizeof(uint16_t));
            offset += sizeof(uint16_t);
            memcpy((void *)&msg.data[offset], &views[i].y, sizeof(uint16_t));
            offset += sizeof(uint16_t);
            memcpy((void *)&msg.data[offset], &views[i].w, sizeof(uint16_t));
            offset += sizeof(uint16_t);
            memcpy((void *)&msg.data[offset], &views[i].h, sizeof(uint16_t));
            offset += sizeof(uint16_t);
        }
    }
    memcpy((void *)&msg.data[offset], &detection_overlay_box, sizeof(bounding_box));
    offset += sizeof(bounding_box);
    memcpy((void *)&msg.data[offset], &single_detection_size, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&msg.data[offset], &num_cameras, sizeof(uint8_t));
}

template <typename StreamName>
inline void pack_view_crop_camera_parameters(message &msg, StreamName &&stream_name, uint8_t view_id, int8_t camera_id) {
    msg.param_type = VIEW_CROP_CAMERA;
    uint16_t offset = 0;
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &view_id, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &camera_id, sizeof(int8_t));
}

template <typename StreamName>
inline void pack_capture_parameters(message &msg, StreamName &&stream_name, bool pic, bool vid, uint16_t num_pics = 0, uint16_t num_vids = 0) {
    msg.param_type     = CAPTURE;
    uint16_t offset     = 0;
    uint8_t cap_flags  = 0x0;
    cap_flags         |= static_cast<uint8_t>(pic ? CAP_FLAG_SINGLE_IMAGE : 0);
    cap_flags         |= static_cast<uint8_t>(vid ? CAP_FLAG_VIDEO : 0);
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &cap_flags, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &num_pics, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&msg.data[offset], &num_vids, sizeof(uint16_t));
}

inline void pack_detection_parameters(
    message &msg, uint8_t mode, uint8_t sorting_mode, float scan_confidence_threshold, float scan_box_overlap, uint8_t creation_score_scale, uint8_t bonus_detection_scale,
    uint8_t bonus_redetection_scale, uint8_t missed_detection_penalty, uint8_t missed_redetection_penalty) {

    msg.param_type           = DETECTION;
    uint16_t offset           = 0;
    uint8_t scan_conf_thresh = static_cast<uint8_t>(scan_confidence_threshold * 255.0f);
    uint8_t scan_box_ovlp    = static_cast<uint8_t>(scan_box_overlap * 255.0f);

    memcpy((void *)&msg.data[offset], &mode, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &sorting_mode, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &scan_conf_thresh, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &scan_box_ovlp, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &creation_score_scale, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &bonus_detection_scale, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &bonus_redetection_scale, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &missed_detection_penalty, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &missed_redetection_penalty, sizeof(uint8_t));
}

inline void pack_tracked_detection_parameters(
    message &msg, uint8_t total_detections, uint8_t index, uint8_t score, int16_t type, float moss_global_yaw, float moss_global_pitch,
    float moss_relative_yaw, float moss_relative_pitch, float autopilot_global_yaw, float autopilot_global_pitch,
    float autopilot_relative_yaw, float autopilot_relative_pitch, float lat, float lon, float alt, float dist, float width, float height,
    uint16_t track_id = 0, uint64_t publish_timestamp_us = 0, uint8_t view_id = UINT8_MAX) {
    msg.param_type = TRACKED_DETECTION;
    uint16_t offset = 0;
    int32_t mrad;
    memcpy((void *)&msg.data[offset], &index, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &score, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &total_detections, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &type, sizeof(int16_t));
    offset += sizeof(int16_t);
    mrad    = static_cast<int32_t>(moss_global_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(moss_global_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(moss_relative_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(moss_relative_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(autopilot_global_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(autopilot_global_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(autopilot_relative_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(autopilot_relative_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(lat * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(lon * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(alt * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(dist * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(float);
    mrad    = static_cast<int32_t>(width * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(float);
    mrad    = static_cast<int32_t>(height * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));

    offset += sizeof(int32_t);
    // Keep this field appended for backward compatibility with older receivers.
    memcpy((void *)&msg.data[offset], &track_id, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&msg.data[offset], &publish_timestamp_us, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    const uint8_t view_id_wire = view_id == UINT8_MAX ? 0U : static_cast<uint8_t>(view_id + 1U);
    memcpy((void *)&msg.data[offset], &view_id_wire, sizeof(uint8_t));
}

template <typename StreamName>
inline void pack_cam_targeting_parameters(
    message &msg, StreamName &&stream_name, uint8_t cam_id, View::TargetingMode targeting_mode, bool euler_delta, float yaw, float pitch, float roll,
    uint8_t stabilize_flags, float x_offset, float y_offset, float target_latitude,
    float target_longitude, float target_altitude, uint16_t track_id = 0, int16_t view_id = -1, bool lock_target = false,
    int32_t crop_camera = CAM_TARGETING_CROP_CAMERA_NO_CHANGE) {
    msg.param_type = CAM_TARGETING;
    uint16_t offset = 0;
    int16_t offs_int;
    int32_t mrad;
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &cam_id, sizeof(uint8_t));
    offset += sizeof(cam_id);
    uint8_t targeting_mode_wire = enum_to_u8(targeting_mode);
    memcpy((void *)&msg.data[offset], &targeting_mode_wire, sizeof(uint8_t));
    offset += sizeof(targeting_mode_wire);
    memcpy((void *)&msg.data[offset], &euler_delta, sizeof(bool));
    offset += sizeof(euler_delta);
    mrad = static_cast<int32_t>(yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(roll * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &stabilize_flags, sizeof(uint8_t));
    offset += sizeof(stabilize_flags);
    offs_int = static_cast<int16_t>(x_offset * S16_MAX_F);
    memcpy((void *)&msg.data[offset], &offs_int, sizeof(int16_t));
    offset += sizeof(int16_t);
    offs_int = static_cast<int16_t>(y_offset * S16_MAX_F);
    memcpy((void *)&msg.data[offset], &offs_int, sizeof(int16_t));
    offset += sizeof(int16_t);
    mrad = static_cast<int32_t>(target_latitude * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(target_longitude * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(target_altitude * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &track_id, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&msg.data[offset], &view_id, sizeof(int16_t));
    offset += sizeof(int16_t);
    memcpy((void *)&msg.data[offset], &lock_target, sizeof(bool));
    offset += sizeof(bool);
    const bool crop_camera_update = crop_camera != CAM_TARGETING_CROP_CAMERA_NO_CHANGE;
    const uint8_t crop_camera_value =
        crop_camera_update ? static_cast<uint8_t>(crop_camera) : 0U;
    const uint32_t crop_camera_magic =
        crop_camera_update ? CAM_TARGETING_CROP_CAMERA_MAGIC : 0U;
    memcpy((void *)&msg.data[offset], &crop_camera_value, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &crop_camera_magic, sizeof(uint32_t));
}

template <typename StreamName>
inline void pack_cam_optics_and_control_parameters(
    message &msg, StreamName &&stream_name, uint8_t cam_id, int8_t zoom, float fov) {
    msg.param_type = CAM_OPTICS_AND_CONTROL;
    uint16_t offset = 0;
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &cam_id, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &zoom, sizeof(int8_t));
    offset += sizeof(int8_t);
    int32_t mrad = static_cast<int32_t>(fov * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
}

template <typename StreamName>
inline void pack_cam_offset_parameters(
    message &msg, StreamName &&stream_name, uint8_t cam, float x, float y, float yaw_global = 0, float pitch_global = 0, float yaw_rel = 0, float pitch_rel = 0) {
    msg.param_type = CAM_OFFSET;
    uint16_t offset = 0;
    int16_t offs_int;
    int32_t mrad;
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &cam, sizeof(uint8_t));
    offset   += sizeof(uint8_t);
    offs_int  = static_cast<int16_t>(x * S16_MAX_F);
    memcpy((void *)&msg.data[offset], &offs_int, sizeof(int16_t));
    offset   += sizeof(int16_t);
    offs_int  = static_cast<int16_t>(y * S16_MAX_F);
    memcpy((void *)&msg.data[offset], &offs_int, sizeof(int16_t));
    offset += sizeof(int16_t);
    mrad    = static_cast<int32_t>(yaw_global * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(pitch_global * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(yaw_rel * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad    = static_cast<int32_t>(pitch_rel * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
}

inline void pack_sensor_parameters(
    message &msg, uint32_t min_exposure, uint32_t max_exposure, uint32_t min_gain, uint32_t max_gain, float target_brightness,
    uint8_t camera_id) {
    msg.param_type = SENSOR;
    uint16_t offset = 0;
    int32_t mm;
    memcpy((void *)&msg.data[offset], &min_exposure, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&msg.data[offset], &max_exposure, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&msg.data[offset], &min_gain, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&msg.data[offset], &max_gain, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    mm = static_cast<int32_t>(target_brightness * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &camera_id, sizeof(uint8_t));
}

template <typename StreamName>
inline void pack_cam_depth_estimation_parameters(message &msg, StreamName &&stream_name, uint8_t cam_id, uint8_t depth_estimation_mode, float depth) {
    msg.param_type = CAM_DEPTH_ESTIMATION;
    uint16_t offset = 0;
    int32_t mm;
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &cam_id, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &depth_estimation_mode, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    mm = static_cast<int32_t>(depth * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
}

template <typename StreamName>
inline void pack_single_target_tracking_parameters(
    message &msg, single_target_tracker_command command, StreamName &&stream_name, uint8_t cam_id, float x_offset, float y_offset,
    uint8_t detection_id, uint16_t zoom_level, float confidence, float moss_global_yaw, float moss_global_pitch,
    float moss_relative_yaw, float moss_relative_pitch, float autopilot_global_yaw, float autopilot_global_pitch,
    float autopilot_relative_yaw, float autopilot_relative_pitch, uint64_t publish_timestamp_us = 0,
    single_target_tracking_status status = single_target_tracking_status::OFF, bool lock_target = false) {

    msg.param_type = SINGLE_TARGET_TRACKING;
    uint16_t offset = 0;
    int32_t mrad;
    uint8_t status_wire = enum_to_u8(status);
    uint8_t command_wire = enum_to_u8(command);
    memcpy((void *)&msg.data[offset], &command_wire, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    copy_stream_name_field(&msg.data[offset], stream_name_source_view(stream_name));
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&msg.data[offset], &cam_id, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    int16_t offs_int = static_cast<int16_t>(x_offset * S16_MAX_F);
    memcpy((void *)&msg.data[offset], &offs_int, sizeof(int16_t));
    offset += sizeof(int16_t);
    offs_int = static_cast<int16_t>(y_offset * S16_MAX_F);
    memcpy((void *)&msg.data[offset], &offs_int, sizeof(int16_t));
    offset += sizeof(int16_t);
    memcpy((void *)&msg.data[offset], &detection_id, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &zoom_level, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    mrad = static_cast<int32_t>(confidence * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(moss_global_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(moss_global_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(moss_relative_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(moss_relative_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(autopilot_global_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(autopilot_global_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(autopilot_relative_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    mrad = static_cast<int32_t>(autopilot_relative_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mrad, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &publish_timestamp_us, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    memcpy((void *)&msg.data[offset], &status_wire, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    const uint8_t lock_target_wire = lock_target ? 1U : 0U;
    memcpy((void *)&msg.data[offset], &lock_target_wire, sizeof(uint8_t));
}

inline void pack_center_target_parameters(message &msg, uint8_t mode)
{
    msg.param_type = CENTER_TARGET;
    memcpy((void *)&msg.data[0], &mode, sizeof(mode));
}

inline void pack_calibration_parameters(
    message &msg, uint8_t cam_id, calibration_command calib_command, calibration_status calib_status,
    uint8_t completed_face_mask, uint8_t mag_progress_percent) {
    msg.param_type = CALIBRATION;
    uint16_t offset = 0;
    uint8_t calib_command_wire = enum_to_u8(calib_command);
    uint8_t calib_status_wire = enum_to_u8(calib_status);
    memcpy((void *)&msg.data[offset], &cam_id, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &calib_command_wire, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &calib_status_wire, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &completed_face_mask, sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&msg.data[offset], &mag_progress_percent, sizeof(uint8_t));
}

inline void pack_navigation_parameters(
    message &msg, float altitude, float visual_lat = 0.0f, float visual_lon = 0.0f,
    float next_waypoint_target_yaw = 0.0f, float next_waypoint_target_pitch = 0.0f,
    float next_waypoint_target_roll = 0.0f, float visual_vel_x = 0.0f,
    float visual_vel_y = 0.0f, float visual_vel_z = 0.0f, float desired_thrust = 0.0f, uint8_t position_quality = 0U) {
    msg.param_type = NAVIGATION;
    uint16_t offset = 0;
    int32_t mm;

    mm = static_cast<int32_t>(altitude * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(visual_lat * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(visual_lon * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(next_waypoint_target_yaw * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(next_waypoint_target_pitch * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(next_waypoint_target_roll * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(visual_vel_x * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(visual_vel_y * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(visual_vel_z * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    mm = static_cast<int32_t>(desired_thrust * 1000.0f);
    memcpy((void *)&msg.data[offset], &mm, sizeof(int32_t));
    offset += sizeof(int32_t);

    memcpy(&msg.data[offset], &position_quality, sizeof(position_quality));
}

inline void pack_debug_parameters(
    message &msg, int32_t param1 = 0, int32_t param2 = 0, int32_t param3 = 0, int32_t param4 = 0,
    int32_t param5 = 0, int32_t param6 = 0, int32_t param7 = 0, int32_t param8 = 0) {
    uint16_t offset = 0;
    memcpy((void *)&msg.data[offset], &param1, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param2, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param3, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param4, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param5, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param6, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param7, sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&msg.data[offset], &param8, sizeof(int32_t));
}

/*
------------------------------------------------------------------------------------------------------------------------
    GET PACKING FUNCTIONS
------------------------------------------------------------------------------------------------------------------------
*/

/*
    Generic function for getting parameters. Specify the parameter type and in some cases the camera index.
*/
inline void pack_get_parameters(message &msg, uint8_t param_type, const char *stream_name = nullptr, uint8_t cam = 255) {
    msg.version      = VERSION;
    msg.message_type = GET_PARAMETERS;
    msg.param_type   = param_type;
    if (stream_name != nullptr) {
        copy_stream_name_field(&msg.data[0], stream_name_source_view(stream_name));
    } else {
        memset((void *)&msg.data[0], 0, STREAM_NAME_SIZE);
    }
    if (cam != 255) {
        msg.data[STREAM_NAME_SIZE] = cam;
    }
}

/*
    Convenience function for TRACKED_DETECTION. Specify the index of the detection to get.
*/
inline void pack_get_tracked_detection(message &msg, uint8_t index) {
    pack_get_parameters(msg, TRACKED_DETECTION);
    pack_tracked_detection_parameters(msg, 0, index, 0, -2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

/*
    Convenience function for TRACKED_DETECTION. Get all detections that are visible on screen.
*/
inline void pack_get_tracked_detection_visible(message &msg) {
    pack_get_parameters(msg, TRACKED_DETECTION);
    pack_tracked_detection_parameters(msg, 0, 254, 0, -2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

/*
    Convenience function for TRACKED_DETECTION. Get all detections.
*/
inline void pack_get_tracked_detection_all(message &msg) {
    pack_get_parameters(msg, TRACKED_DETECTION);
    pack_tracked_detection_parameters(msg, 0, 255, 0, -2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

/*
    Convenience function for CAM_OFFSET. Specify the camera index and offset from center.
*/
inline void pack_get_cam_offset_parameters(message &msg, const char *stream_name, uint8_t cam, float x, float y) {
    pack_get_parameters(msg, CAM_OFFSET, stream_name, cam);
    pack_cam_offset_parameters(msg, stream_name, cam, x, y);
}

inline void pack_get_navigation_parameters(message &msg) {
    pack_get_parameters(msg, NAVIGATION);
}

inline void pack_get_view_crop_camera_parameters(message &msg, const char *stream_name, uint8_t view_id) {
    pack_get_parameters(msg, VIEW_CROP_CAMERA, stream_name, view_id);
}

/*
------------------------------------------------------------------------------------------------------------------------
    SET PACKING FUNCTIONS

    For each parameter type there is one pack function.
------------------------------------------------------------------------------------------------------------------------
*/
inline void pack_set_ai_parameters(
    message &msg, bool run_ai, const char *scan_model_name) {
    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_ai_parameters(msg, run_ai, scan_model_name);
}

inline void pack_set_video_output_parameters(
    message &msg, const char *stream_name, uint16_t width, uint16_t height, uint8_t fps, uint8_t layout_mode, uint8_t detection_overlay_mode) {
    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_video_output_parameters(msg, stream_name, width, height, fps, layout_mode, detection_overlay_mode);
}

inline void pack_set_view_crop_camera_parameters(message &msg, const char *stream_name, uint8_t view_id, int8_t camera_id) {
    msg.version = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_view_crop_camera_parameters(msg, stream_name, view_id, camera_id);
}

inline void pack_set_capture_parameters(message &msg, const char *stream_name, bool pic, bool vid) {
    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_capture_parameters(msg, stream_name, pic, vid);
}

inline void pack_set_detection_parameters(
    message &msg, uint8_t mode, uint8_t sorting_mode, float scan_confidence_threshold, float scan_box_overlap, 
    uint8_t creation_score_scale, uint8_t bonus_detection_scale,
    uint8_t bonus_redetection_scale, uint8_t missed_detection_penalty, uint8_t missed_redetection_penalty) {

    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_detection_parameters(
        msg, mode, sorting_mode, scan_confidence_threshold, scan_box_overlap, creation_score_scale, 
        bonus_detection_scale, bonus_redetection_scale, missed_detection_penalty, missed_redetection_penalty);
}

inline void pack_set_cam_targeting_parameters(
    message &msg, const char *stream_name, uint8_t cam_id, View::TargetingMode targeting_mode, bool euler_delta, float yaw, float pitch, float roll,
    uint8_t stabilize_flags, float x_offset, float y_offset, float target_latitude,
    float target_longitude, float target_altitude, uint16_t track_id = 0, int16_t view_id = -1, bool lock_target = false,
    int32_t crop_camera = CAM_TARGETING_CROP_CAMERA_NO_CHANGE) {

    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_cam_targeting_parameters(
        msg, stream_name, cam_id, targeting_mode, euler_delta, yaw, pitch, roll, stabilize_flags, x_offset, y_offset,
        target_latitude, target_longitude, target_altitude, track_id, view_id, lock_target, crop_camera);
}

inline void pack_set_cam_targeting_crop_camera_parameters(
    message &msg, const char *stream_name, uint8_t view_id, int32_t crop_camera) {
    msg = {};
    pack_set_cam_targeting_parameters(
        msg, stream_name, view_id, static_cast<View::TargetingMode>(UINT8_MAX), false,
        0.0f, 0.0f, 0.0f, 0x8, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0, -1, false, crop_camera);
}

inline void pack_set_cam_optics_and_control_parameters(
    message &msg, const char *stream_name, uint8_t cam_id, int8_t zoom, float fov) {

    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_cam_optics_and_control_parameters(msg, stream_name, cam_id, zoom, fov);
}

inline void pack_set_sensor_parameters(
    message &msg, uint32_t min_exposure, uint32_t max_exposure, uint32_t min_gain, uint32_t max_gain, float target_brightness,
    uint8_t camera_id) {
    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;  
    pack_sensor_parameters(msg, min_exposure, max_exposure, min_gain, max_gain, target_brightness, camera_id);
}

inline void pack_set_cam_depth_estimation_parameters(message &msg, const char *stream_name, uint8_t cam_id, uint8_t depth_estimation_mode) {
    msg.version = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_cam_depth_estimation_parameters(msg, stream_name, cam_id, depth_estimation_mode, 0.0f);
}

inline void pack_set_single_target_tracking_parameters(
    message &msg, single_target_tracker_command command, const char *stream_name, uint8_t cam_id, float x_offset, float y_offset,
    uint8_t detection_id, uint16_t zoom_level, float confidence, float moss_global_yaw, float moss_global_pitch,
    float moss_relative_yaw, float moss_relative_pitch, float autopilot_global_yaw, float autopilot_global_pitch,
    float autopilot_relative_yaw, float autopilot_relative_pitch, bool lock_target = false) {
    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_single_target_tracking_parameters(msg, command, stream_name, cam_id, x_offset, y_offset,
        detection_id, zoom_level, confidence, moss_global_yaw, moss_global_pitch, moss_relative_yaw, moss_relative_pitch,
        autopilot_global_yaw, autopilot_global_pitch, autopilot_relative_yaw, autopilot_relative_pitch,
        0, single_target_tracking_status::OFF, lock_target);
}

inline void pack_set_calibration_parameters(message &msg, uint8_t cam_id, calibration_command calib_command) {
    msg.version      = VERSION;
    msg.message_type = SET_PARAMETERS;
    pack_calibration_parameters(msg, cam_id, calib_command, CALIBRATION_STATUS_NOT_STARTED, 0, 0);
}

inline void pack_debug_message(
    message &msg, int32_t param1 = 0, int32_t param2 = 0, int32_t param3 = 0, int32_t param4 = 0,
    int32_t param5 = 0, int32_t param6 = 0, int32_t param7 = 0, int32_t param8 = 0) {
    msg.version = VERSION;
    msg.message_type = DEBUG;
    msg.param_type = 0;
    msg.interval_ms = 0;
    pack_debug_parameters(msg, param1, param2, param3, param4, param5, param6, param7, param8);
}

/*
------------------------------------------------------------------------------------------------------------------------
    PARAMETER UNPACKING

    For each parameter type there is one unpack function.
------------------------------------------------------------------------------------------------------------------------
*/
inline void unpack_system_status_parameters(message &raw_msg, system_status_parameters &params) {
    uint8_t offset = 0;
    int32_t mrad;
    uint8_t status_wire;
    memcpy((void *)&status_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.status = u8_to_enum<app_status>(status_wire);
    offset += sizeof(uint8_t);
    memcpy((void *)&params.error, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.jetson_temp  = static_cast<float>(mrad) / 1000.0f;
}

inline void unpack_ai_parameters(message &raw_msg, ai_parameters &params) {
    uint8_t offset = 0;
    memcpy((void *)&params.run_ai, (void *)&raw_msg.data[offset], sizeof(bool));
    offset += sizeof(bool);
    memcpy((void *)&params.scan_model_name, (void *)&raw_msg.data[offset], 16);
}

inline void unpack_model_parameters(message &raw_msg, model_parameters &params) {
    memcpy((void *)&params.model_name, (void *)&raw_msg.data[0], 16);
}

inline void unpack_video_output_parameters(message &raw_msg, video_output_parameters &params) {
    uint16_t offset = 0;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.width, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&params.height, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&params.fps, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.layout_mode, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.detection_overlay_mode, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.num_user_views, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    if (params.num_user_views > 4) params.num_user_views = 4;
    for (uint8_t i = 0; i < params.num_user_views; i++) {
        memcpy((void *)&params.views[i].x, (void *)&raw_msg.data[offset], sizeof(uint16_t));
        offset += sizeof(uint16_t);
        memcpy((void *)&params.views[i].y, (void *)&raw_msg.data[offset], sizeof(uint16_t));
        offset += sizeof(uint16_t);
        memcpy((void *)&params.views[i].w, (void *)&raw_msg.data[offset], sizeof(uint16_t));
        offset += sizeof(uint16_t);
        memcpy((void *)&params.views[i].h, (void *)&raw_msg.data[offset], sizeof(uint16_t));
        offset += sizeof(uint16_t);
    }
    memcpy((void *)&params.detection_overlay_box, (void *)&raw_msg.data[offset], sizeof(bounding_box));
    offset += sizeof(bounding_box);
    memcpy((void *)&params.single_detection_size, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    params.num_cameras = 0;
    if (offset + sizeof(uint8_t) <= PARAMCOUNT) {
        memcpy((void *)&params.num_cameras, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    }
}

inline void unpack_view_crop_camera_parameters(message &raw_msg, view_crop_camera_parameters &params) {
    uint16_t offset = 0;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.view_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    params.camera_id = CAM_TARGETING_CROP_CAMERA_AUTOMATIC;
    if (raw_msg.message_type != GET_PARAMETERS) {
        memcpy((void *)&params.camera_id, (void *)&raw_msg.data[offset], sizeof(int8_t));
    }
}

inline void unpack_capture_parameters(message &raw_msg, capture_parameters &params) {
    uint16_t offset = 0;
    uint8_t cap_flags;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&cap_flags, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.cap_single_image = static_cast<bool>(cap_flags & CAP_FLAG_SINGLE_IMAGE);
    params.record_video     = static_cast<bool>(cap_flags & CAP_FLAG_VIDEO);
    offset += sizeof(uint8_t);
    memcpy((void *)&params.images_captured, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&params.videos_captured, (void *)&raw_msg.data[offset], sizeof(uint16_t));
}

inline void unpack_detection_parameters(message &raw_msg, detection_parameters &params) {
    uint16_t offset = 0;
    uint8_t scan_conf_thresh;
    uint8_t scan_box_ovlp;
    memcpy(&params.mode, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.sorting_mode, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&scan_conf_thresh, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.scan_confidence_threshold  = static_cast<float>(scan_conf_thresh) / 255.0f;
    offset += sizeof(uint8_t);
    memcpy(&scan_box_ovlp, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.scan_box_overlap  = static_cast<float>(scan_box_ovlp) / 255.0f;
    offset += sizeof(uint8_t);
    memcpy(&params.creation_score_scale, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.bonus_detection_scale, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.bonus_redetection_scale, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.missed_detection_penalty, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.missed_redetection_penalty, (void *)&raw_msg.data[offset], sizeof(uint8_t));
}

inline void unpack_tracked_detection_parameters(message &raw_msg, tracked_detection_parameters &params) {
    uint16_t offset = 0;
    int32_t mrad;
    memcpy(&params.index, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.score, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.total_detections, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(&params.type, (void *)&raw_msg.data[offset], sizeof(int16_t));
    offset += sizeof(int16_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_global_yaw  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_global_pitch  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_relative_yaw  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_relative_pitch  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_global_yaw = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_global_pitch = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_relative_yaw = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_relative_pitch = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.latitude  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.longitude  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.altitude  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.distance = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.width = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy(&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.height = static_cast<float>(mrad) / 1000.0f;
    
    offset += sizeof(int32_t);
    params.track_id = 0;
    // Appended tail fields stay within the fixed-size message::data payload.
    memcpy(&params.track_id, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    params.publish_timestamp_us = 0;
    memcpy(&params.publish_timestamp_us, (void *)&raw_msg.data[offset], sizeof(uint64_t));
    offset += sizeof(uint64_t);
    params.view_id = UINT8_MAX;
    uint8_t view_id_wire = 0;
    memcpy(&view_id_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    if (view_id_wire > 0) {
        params.view_id = static_cast<uint8_t>(view_id_wire - 1U);
    }
}

inline void unpack_cam_targeting_parameters(message &raw_msg, cam_targeting_parameters &params) {
    uint16_t offset = 0;
    int32_t mrad;
    int16_t offs_int;
    uint8_t targeting_mode_wire;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.cam_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&targeting_mode_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.targeting_mode = u8_to_enum<View::TargetingMode>(targeting_mode_wire);
    offset += sizeof(uint8_t);
    memcpy((void *)&params.euler_delta, (void *)&raw_msg.data[offset], sizeof(bool));
    offset += sizeof(bool);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.yaw = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.pitch = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.roll = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&params.stabilize_flags, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&offs_int, (void *)&raw_msg.data[offset], sizeof(int16_t));
    params.x_offset = static_cast<float>(offs_int) / S16_MAX_F;
    offset += sizeof(int16_t);
    memcpy((void *)&offs_int, (void *)&raw_msg.data[offset], sizeof(int16_t));
    params.y_offset = static_cast<float>(offs_int) / S16_MAX_F;
    offset += sizeof(int16_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.target_latitude = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.target_longitude = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.target_altitude = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    params.track_id = 0;
    memcpy((void *)&params.track_id, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    params.view_id = -1;
    memcpy((void *)&params.view_id, (void *)&raw_msg.data[offset], sizeof(int16_t));
    offset += sizeof(int16_t);
    params.lock_target = false;
    memcpy((void *)&params.lock_target, (void *)&raw_msg.data[offset], sizeof(bool));
    offset += sizeof(bool);
    params.crop_camera = CAM_TARGETING_CROP_CAMERA_NO_CHANGE;
    uint8_t crop_camera_value = 0;
    uint32_t crop_camera_magic = 0;
    memcpy((void *)&crop_camera_value, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&crop_camera_magic, (void *)&raw_msg.data[offset], sizeof(uint32_t));
    if (crop_camera_magic == CAM_TARGETING_CROP_CAMERA_MAGIC) {
        params.crop_camera = static_cast<int32_t>(crop_camera_value);
    }
}

inline void unpack_cam_optics_and_control_parameters(message &raw_msg, cam_optics_and_control_parameters &params) {
    uint16_t offset = 0;
    int32_t mrad;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.cam_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.zoom, (void *)&raw_msg.data[offset], sizeof(int8_t));
    offset += sizeof(int8_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.fov = static_cast<float>(mrad) / 1000.0f;
}

inline void unpack_cam_offset_parameters(message &raw_msg, cam_offset_parameters &params) {
    int16_t x, y;
    int32_t mrad;
    uint16_t offset = 0;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.cam_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&x, (void *)&raw_msg.data[offset], sizeof(int16_t));
    offset += sizeof(int16_t);
    memcpy((void *)&y, (void *)&raw_msg.data[offset], sizeof(int16_t));
    offset += sizeof(int16_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.yaw_global    = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.pitch_global  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.yaw_rel    = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.pitch_rel  = static_cast<float>(mrad) / 1000.0f;
    params.x      = static_cast<float>(x) / S16_MAX_F;
    params.y      = static_cast<float>(y) / S16_MAX_F;
}

inline void unpack_sensor_parameters(message &raw_msg, sensor_parameters &params) {
    uint16_t offset = 0;
    int32_t mm;
    memcpy((void *)&params.min_exposure, (void *)&raw_msg.data[offset], sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&params.max_exposure, (void *)&raw_msg.data[offset], sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&params.min_gain, (void *)&raw_msg.data[offset], sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&params.max_gain, (void *)&raw_msg.data[offset], sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.target_brightness = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&params.camera_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
}

inline void unpack_cam_depth_estimation_parameters(message &raw_msg, cam_depth_estimation_parameters &params) {
    uint8_t offset = 0;
    int32_t mm;
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.cam_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.depth_estimation_mode, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.depth = static_cast<float>(mm) / 1000.0f;
}

inline void unpack_single_target_tracking_parameters(message &raw_msg, single_target_tracking_parameters &params) {
    uint8_t offset = 0;
    int32_t mrad;
    int16_t offs_int;
    uint8_t status_wire;
    uint8_t command_wire;
    uint8_t lock_target_wire;
    memcpy((void *)&command_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.command = u8_to_enum<single_target_tracker_command>(command_wire);
    offset += sizeof(uint8_t);
    memcpy((void *)&params.stream_name, (void *)&raw_msg.data[offset], STREAM_NAME_SIZE);
    offset += STREAM_NAME_SIZE;
    memcpy((void *)&params.cam_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&offs_int, (void *)&raw_msg.data[offset], sizeof(int16_t));
    params.x_offset = static_cast<float>(offs_int) / S16_MAX_F;
    offset += sizeof(int16_t);
    memcpy((void *)&offs_int, (void *)&raw_msg.data[offset], sizeof(int16_t));
    params.y_offset = static_cast<float>(offs_int) / S16_MAX_F;
    offset += sizeof(int16_t);
    memcpy((void *)&params.detection_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.zoom_level, (void *)&raw_msg.data[offset], sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.confidence  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_global_yaw  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_global_pitch  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_relative_yaw  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.moss_relative_pitch  = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_global_yaw = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_global_pitch = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_relative_yaw = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    memcpy((void *)&mrad, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.autopilot_relative_pitch = static_cast<float>(mrad) / 1000.0f;
    offset += sizeof(int32_t);
    params.publish_timestamp_us = 0;
    memcpy((void *)&params.publish_timestamp_us, (void *)&raw_msg.data[offset], sizeof(uint64_t));
    offset += sizeof(uint64_t);
    params.status = single_target_tracking_status::OFF;
    status_wire = enum_to_u8(single_target_tracking_status::OFF);
    if (offset + sizeof(uint8_t) <= PARAMCOUNT) {
        memcpy((void *)&status_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
        if (status_wire <= enum_to_u8(single_target_tracking_status::DROPPED)) {
            params.status = u8_to_enum<single_target_tracking_status>(status_wire);
        }
        offset += sizeof(uint8_t);
    }

    params.lock_target = false;
    lock_target_wire = 0;
    if (offset + sizeof(uint8_t) <= PARAMCOUNT) {
        memcpy((void *)&lock_target_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
        params.lock_target = lock_target_wire != 0;
    }
}

inline void unpack_center_target_parameters(
    const message &msg, center_target_parameters &params)
{
    std::memcpy(&params.mode, &msg.data[0], sizeof(params.mode));
}

inline void unpack_calibration_parameters(message &raw_msg, calibration_parameters &params) {
    uint8_t offset = 0;
    uint8_t calib_command_wire;
    uint8_t calib_status_wire;
    memcpy((void *)&params.cam_id, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&calib_command_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.calib_command = u8_to_enum<calibration_command>(calib_command_wire);
    offset += sizeof(uint8_t);
    memcpy((void *)&calib_status_wire, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    params.calib_status = u8_to_enum<calibration_status>(calib_status_wire);
    offset += sizeof(uint8_t);
    memcpy((void *)&params.completed_face_mask, (void *)&raw_msg.data[offset], sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy((void *)&params.mag_progress_percent, (void *)&raw_msg.data[offset], sizeof(uint8_t));
}

inline void unpack_navigation_parameters(message &raw_msg, navigation_parameters &params) {
    uint8_t offset = 0;
    int32_t mm;

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.altitude = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.visual_lat = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.visual_lon = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.next_waypoint_target_yaw = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.next_waypoint_target_pitch = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.next_waypoint_target_roll = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.visual_vel_x = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.visual_vel_y = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.visual_vel_z = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy((void *)&mm, (void *)&raw_msg.data[offset], sizeof(int32_t));
    params.desired_thrust = static_cast<float>(mm) / 1000.0f;
    offset += sizeof(int32_t);

    memcpy(&params.position_quality, (void *)&raw_msg.data[offset], sizeof(uint8_t));
}

inline void unpack_debug_parameters(message &raw_msg, debug_parameters &params) {
    uint16_t offset = 0;
    memcpy((void *)&params.param1, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param2, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param3, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param4, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param5, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param6, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param7, (void *)&raw_msg.data[offset], sizeof(int32_t));
    offset += sizeof(int32_t);
    memcpy((void *)&params.param8, (void *)&raw_msg.data[offset], sizeof(int32_t));
}

// CHECK_SUM stuff
enum CRC8TYPE{
    AUTOSAR,
    BLUETOOTH,
    CDMA2000,
    DARC,
    DVB_S2,
    GSM_A,
    GSM_B,
    HITAG,
    I_432_1,
    I_CODE,
    LTE,
    MAXIN_DOW,
    MIFARE_MAD,
    NRSC_5,
    OPENSAFETY,
    ROHC,
    SAE_J1850,
    SMBUS,
    TECH_3250,
    WCDMA
};

struct crc8 {
    crc8() : final_xor(0x00), init_val(0x00), polynomial(0x07), reflect_in(false), reflect_out(false) {}
    crc8(uint8_t key, uint8_t initial_value = 0x00, uint8_t final_xor_value = 0x00, bool b_reflection_in = false, bool b_reflection_out = false) : 
                                        final_xor(final_xor_value), init_val(initial_value), polynomial(key), reflect_in(b_reflection_in), reflect_out(b_reflection_out){}
    crc8(int preset){
        switch (preset)
        {
            case CRC8TYPE::AUTOSAR:
            {
                this->polynomial = 0x2F;
                this->init_val = 0xFF;
                this->final_xor = 0xFF;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::BLUETOOTH:
            {
                this->polynomial = 0xA7;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = true;
                this->reflect_out = true;
                break;
            }
            case CRC8TYPE::CDMA2000:
            {
                this->polynomial = 0x9B;
                this->init_val = 0xFF;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::DARC:
            {
                this->polynomial = 0x39;
                this->init_val = 0xFF;
                this->final_xor = 0x00;
                this->reflect_in = true;
                this->reflect_out = true;            
                break;
            }
            case CRC8TYPE::DVB_S2:
            {
                this->polynomial = 0xD5;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::GSM_A:
            {
                this->polynomial = 0x1D;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::GSM_B:
            {
                this->polynomial = 0x49;
                this->init_val = 0x00;
                this->final_xor = 0xFF;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::HITAG:
            {
                this->polynomial = 0x1D;
                this->init_val = 0xFF;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::I_432_1:
            {
                this->polynomial = 0x07;
                this->init_val = 0x00;
                this->final_xor = 0x55;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::I_CODE:
            {
                this->polynomial = 0x1D;
                this->init_val = 0xFD;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;    
                break;
            }
            case CRC8TYPE::LTE:
            {
                this->polynomial = 0x9B;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::MAXIN_DOW:
            {
                this->polynomial = 0x31;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = true;
                this->reflect_out = true;
                break;
            }
            case CRC8TYPE::MIFARE_MAD:
            {
                this->polynomial = 0x1D;
                this->init_val = 0xC7;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::NRSC_5:
            {
                this->polynomial = 0x31;
                this->init_val = 0xFF;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::OPENSAFETY:
            {
                this->polynomial = 0X2F;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::ROHC:
            {
                this->polynomial = 0x07;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = true;
                this->reflect_out = true;
                break;
            }
            case CRC8TYPE::SAE_J1850:
            {
                this->polynomial = 0x1D;
                this->init_val = 0xFF;
                this->final_xor = 0xFF;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::SMBUS:
            {
                this->polynomial = 0x07;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = false;
                this->reflect_out = false;
                break;
            }
            case CRC8TYPE::TECH_3250:
            {
                this->polynomial = 0x1D;
                this->init_val = 0xFF;
                this->final_xor = 0x00;
                this->reflect_in = true;
                this->reflect_out = true;
                break;
            }
            case CRC8TYPE::WCDMA:
            {
                this->polynomial = 0x9B;
                this->init_val = 0x00;
                this->final_xor = 0x00;
                this->reflect_in = true;
                this->reflect_out = true;
                break;
            }
        }
    }
    uint8_t reflect(uint8_t data) {
        uint8_t reflection = 0x00;
        for (uint8_t bit = 0; bit < 8; ++bit) {
            if (data & (1 << bit)) {
                reflection |= (1 << (7 - bit));
            }
        }
        return reflection;
    }

    uint8_t crc(uint8_t* data, uint32_t n_bytes) {
        uint8_t crc_ret = init_val;

        for (uint32_t byte = 0; byte < n_bytes; ++byte) {
            uint8_t current_byte = reflect_in ? reflect(data[byte]) : data[byte];
            crc_ret ^= current_byte;
            for (uint8_t bit = 0; bit < 8; ++bit) {
                if (crc_ret & 0x80) {
                    crc_ret = (crc_ret << 1) ^ polynomial;
                } else {
                    crc_ret <<= 1;
                }
            }
        }
        crc_ret = reflect_out ? reflect(crc_ret) : crc_ret;
        return crc_ret ^ final_xor;
    }
    uint8_t final_xor = 0x00;
    uint8_t init_val = 0x00;
    uint8_t filler = 0x00;
    uint8_t polynomial = 0x07;
    bool reflect_in = false;
    bool reflect_out = false;
};

inline void add_checksum_for_digiview_message(message& msg) {
    crc8 checksum_generator(CRC8TYPE::BLUETOOTH);
    msg.checksum = checksum_generator.crc(reinterpret_cast<uint8_t *>(&msg), offsetof(message, checksum));
}

#endif // MSG_DEFS_HPP

