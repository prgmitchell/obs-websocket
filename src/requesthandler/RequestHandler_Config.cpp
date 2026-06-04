/*
obs-websocket
Copyright (C) 2016-2021 Stephane Lepin <stephane.lepin@gmail.com>
Copyright (C) 2020-2021 Kyle Manning <tt2468@gmail.com>

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <QMainWindow>
#include <util/config-file.h>

#include <filesystem>

#include "RequestHandler.h"

#define GLOBAL_PERSISTENT_DATA_FILE_NAME "persistent_data.json"

static json StringOrNull(const char *value)
{
	return value ? json(value) : json(nullptr);
}

static const char *GetEncoderTypeString(enum obs_encoder_type type)
{
	switch (type) {
	case OBS_ENCODER_AUDIO:
		return "OBS_ENCODER_AUDIO";
	case OBS_ENCODER_VIDEO:
		return "OBS_ENCODER_VIDEO";
	default:
		return "OBS_ENCODER_UNKNOWN";
	}
}

static bool GetEncoderTypeFromString(const std::string &type, enum obs_encoder_type &ret)
{
	if (type == "OBS_ENCODER_AUDIO") {
		ret = OBS_ENCODER_AUDIO;
		return true;
	}
	if (type == "OBS_ENCODER_VIDEO") {
		ret = OBS_ENCODER_VIDEO;
		return true;
	}

	return false;
}

static const char *GetPropertyTypeString(enum obs_property_type type)
{
	switch (type) {
	case OBS_PROPERTY_BOOL:
		return "OBS_PROPERTY_BOOL";
	case OBS_PROPERTY_INT:
		return "OBS_PROPERTY_INT";
	case OBS_PROPERTY_FLOAT:
		return "OBS_PROPERTY_FLOAT";
	case OBS_PROPERTY_TEXT:
		return "OBS_PROPERTY_TEXT";
	case OBS_PROPERTY_PATH:
		return "OBS_PROPERTY_PATH";
	case OBS_PROPERTY_LIST:
		return "OBS_PROPERTY_LIST";
	case OBS_PROPERTY_COLOR:
		return "OBS_PROPERTY_COLOR";
	case OBS_PROPERTY_BUTTON:
		return "OBS_PROPERTY_BUTTON";
	case OBS_PROPERTY_FONT:
		return "OBS_PROPERTY_FONT";
	case OBS_PROPERTY_EDITABLE_LIST:
		return "OBS_PROPERTY_EDITABLE_LIST";
	case OBS_PROPERTY_FRAME_RATE:
		return "OBS_PROPERTY_FRAME_RATE";
	case OBS_PROPERTY_GROUP:
		return "OBS_PROPERTY_GROUP";
	case OBS_PROPERTY_COLOR_ALPHA:
		return "OBS_PROPERTY_COLOR_ALPHA";
	default:
		return "OBS_PROPERTY_INVALID";
	}
}

static const char *GetNumberTypeString(enum obs_number_type type)
{
	switch (type) {
	case OBS_NUMBER_SCROLLER:
		return "OBS_NUMBER_SCROLLER";
	case OBS_NUMBER_SLIDER:
		return "OBS_NUMBER_SLIDER";
	default:
		return "OBS_NUMBER_UNKNOWN";
	}
}

static const char *GetTextTypeString(enum obs_text_type type)
{
	switch (type) {
	case OBS_TEXT_DEFAULT:
		return "OBS_TEXT_DEFAULT";
	case OBS_TEXT_PASSWORD:
		return "OBS_TEXT_PASSWORD";
	case OBS_TEXT_MULTILINE:
		return "OBS_TEXT_MULTILINE";
	case OBS_TEXT_INFO:
		return "OBS_TEXT_INFO";
	default:
		return "OBS_TEXT_UNKNOWN";
	}
}

static const char *GetTextInfoTypeString(enum obs_text_info_type type)
{
	switch (type) {
	case OBS_TEXT_INFO_NORMAL:
		return "OBS_TEXT_INFO_NORMAL";
	case OBS_TEXT_INFO_WARNING:
		return "OBS_TEXT_INFO_WARNING";
	case OBS_TEXT_INFO_ERROR:
		return "OBS_TEXT_INFO_ERROR";
	default:
		return "OBS_TEXT_INFO_UNKNOWN";
	}
}

static const char *GetPathTypeString(enum obs_path_type type)
{
	switch (type) {
	case OBS_PATH_FILE:
		return "OBS_PATH_FILE";
	case OBS_PATH_FILE_SAVE:
		return "OBS_PATH_FILE_SAVE";
	case OBS_PATH_DIRECTORY:
		return "OBS_PATH_DIRECTORY";
	default:
		return "OBS_PATH_UNKNOWN";
	}
}

static const char *GetComboTypeString(enum obs_combo_type type)
{
	switch (type) {
	case OBS_COMBO_TYPE_EDITABLE:
		return "OBS_COMBO_TYPE_EDITABLE";
	case OBS_COMBO_TYPE_LIST:
		return "OBS_COMBO_TYPE_LIST";
	case OBS_COMBO_TYPE_RADIO:
		return "OBS_COMBO_TYPE_RADIO";
	default:
		return "OBS_COMBO_TYPE_INVALID";
	}
}

static const char *GetComboFormatString(enum obs_combo_format format)
{
	switch (format) {
	case OBS_COMBO_FORMAT_INT:
		return "OBS_COMBO_FORMAT_INT";
	case OBS_COMBO_FORMAT_FLOAT:
		return "OBS_COMBO_FORMAT_FLOAT";
	case OBS_COMBO_FORMAT_STRING:
		return "OBS_COMBO_FORMAT_STRING";
	case OBS_COMBO_FORMAT_BOOL:
		return "OBS_COMBO_FORMAT_BOOL";
	default:
		return "OBS_COMBO_FORMAT_INVALID";
	}
}

static const char *GetEditableListTypeString(enum obs_editable_list_type type)
{
	switch (type) {
	case OBS_EDITABLE_LIST_TYPE_STRINGS:
		return "OBS_EDITABLE_LIST_TYPE_STRINGS";
	case OBS_EDITABLE_LIST_TYPE_FILES:
		return "OBS_EDITABLE_LIST_TYPE_FILES";
	case OBS_EDITABLE_LIST_TYPE_FILES_AND_URLS:
		return "OBS_EDITABLE_LIST_TYPE_FILES_AND_URLS";
	default:
		return "OBS_EDITABLE_LIST_TYPE_UNKNOWN";
	}
}

static const char *GetGroupTypeString(enum obs_group_type type)
{
	switch (type) {
	case OBS_GROUP_NORMAL:
		return "OBS_GROUP_NORMAL";
	case OBS_GROUP_CHECKABLE:
		return "OBS_GROUP_CHECKABLE";
	default:
		return "OBS_COMBO_INVALID";
	}
}

static const char *GetButtonTypeString(enum obs_button_type type)
{
	switch (type) {
	case OBS_BUTTON_DEFAULT:
		return "OBS_BUTTON_DEFAULT";
	case OBS_BUTTON_URL:
		return "OBS_BUTTON_URL";
	default:
		return "OBS_BUTTON_UNKNOWN";
	}
}

static json GetEncoderCapsJson(uint32_t caps)
{
	json ret;
	ret["raw"] = caps;
	ret["deprecated"] = !!(caps & OBS_ENCODER_CAP_DEPRECATED);
	ret["passTexture"] = !!(caps & OBS_ENCODER_CAP_PASS_TEXTURE);
	ret["dynamicBitrate"] = !!(caps & OBS_ENCODER_CAP_DYN_BITRATE);
	ret["internal"] = !!(caps & OBS_ENCODER_CAP_INTERNAL);
	ret["roi"] = !!(caps & OBS_ENCODER_CAP_ROI);
	ret["scaling"] = !!(caps & OBS_ENCODER_CAP_SCALING);
	return ret;
}

static json GetFramesPerSecondJson(const struct media_frames_per_second &fps)
{
	json ret;
	ret["numerator"] = fps.numerator;
	ret["denominator"] = fps.denominator;
	return ret;
}

static json GetFrameRateItems(obs_property_t *property)
{
	json ret;
	json options = json::array();
	size_t optionCount = obs_property_frame_rate_options_count(property);
	for (size_t i = 0; i < optionCount; i++) {
		json item;
		item["optionName"] = StringOrNull(obs_property_frame_rate_option_name(property, i));
		item["optionDescription"] = StringOrNull(obs_property_frame_rate_option_description(property, i));
		options.push_back(item);
	}
	ret["options"] = options;

	json ranges = json::array();
	size_t rangeCount = obs_property_frame_rate_fps_ranges_count(property);
	for (size_t i = 0; i < rangeCount; i++) {
		json item;
		item["minimum"] = GetFramesPerSecondJson(obs_property_frame_rate_fps_range_min(property, i));
		item["maximum"] = GetFramesPerSecondJson(obs_property_frame_rate_fps_range_max(property, i));
		ranges.push_back(item);
	}
	ret["ranges"] = ranges;

	return ret;
}

static json GetPropertiesJson(obs_properties_t *properties)
{
	json ret = json::array();

	if (!properties)
		return ret;

	obs_property_t *property = obs_properties_first(properties);
	while (property) {
		json item;
		enum obs_property_type propertyType = obs_property_get_type(property);

		item["propertyName"] = StringOrNull(obs_property_name(property));
		item["propertyDescription"] = StringOrNull(obs_property_description(property));
		item["propertyLongDescription"] = StringOrNull(obs_property_long_description(property));
		item["propertyType"] = GetPropertyTypeString(propertyType);
		item["propertyEnabled"] = obs_property_enabled(property);
		item["propertyVisible"] = obs_property_visible(property);

		switch (propertyType) {
		case OBS_PROPERTY_INT:
			item["minimum"] = obs_property_int_min(property);
			item["maximum"] = obs_property_int_max(property);
			item["step"] = obs_property_int_step(property);
			item["numberType"] = GetNumberTypeString(obs_property_int_type(property));
			item["suffix"] = StringOrNull(obs_property_int_suffix(property));
			break;
		case OBS_PROPERTY_FLOAT:
			item["minimum"] = obs_property_float_min(property);
			item["maximum"] = obs_property_float_max(property);
			item["step"] = obs_property_float_step(property);
			item["numberType"] = GetNumberTypeString(obs_property_float_type(property));
			item["suffix"] = StringOrNull(obs_property_float_suffix(property));
			break;
		case OBS_PROPERTY_TEXT:
			item["textType"] = GetTextTypeString(obs_property_text_type(property));
			item["textMonospace"] = obs_property_text_monospace(property);
			item["textInfoType"] = GetTextInfoTypeString(obs_property_text_info_type(property));
			item["textInfoWordWrap"] = obs_property_text_info_word_wrap(property);
			break;
		case OBS_PROPERTY_PATH:
			item["pathType"] = GetPathTypeString(obs_property_path_type(property));
			item["pathFilter"] = StringOrNull(obs_property_path_filter(property));
			item["pathDefaultPath"] = StringOrNull(obs_property_path_default_path(property));
			break;
		case OBS_PROPERTY_LIST:
			item["listType"] = GetComboTypeString(obs_property_list_type(property));
			item["listFormat"] = GetComboFormatString(obs_property_list_format(property));
			item["propertyItems"] = Utils::Obs::ArrayHelper::GetListPropertyItems(property);
			break;
		case OBS_PROPERTY_EDITABLE_LIST:
			item["editableListType"] = GetEditableListTypeString(obs_property_editable_list_type(property));
			item["editableListFilter"] = StringOrNull(obs_property_editable_list_filter(property));
			item["editableListDefaultPath"] = StringOrNull(obs_property_editable_list_default_path(property));
			break;
		case OBS_PROPERTY_FRAME_RATE:
			item["frameRate"] = GetFrameRateItems(property);
			break;
		case OBS_PROPERTY_GROUP:
			item["groupType"] = GetGroupTypeString(obs_property_group_type(property));
			item["properties"] = GetPropertiesJson(obs_property_group_content(property));
			break;
		case OBS_PROPERTY_BUTTON:
			item["buttonType"] = GetButtonTypeString(obs_property_button_type(property));
			item["buttonUrl"] = StringOrNull(obs_property_button_url(property));
			break;
		default:;
		}

		ret.push_back(item);
		obs_property_next(&property);
	}

	return ret;
}

static bool EncoderKindExists(const std::string &encoderKind)
{
	size_t idx = 0;
	const char *kind;
	while (obs_enum_encoder_types(idx++, &kind)) {
		if (encoderKind == kind)
			return true;
	}

	return false;
}

static std::string GetProfileOutputEncoderSettingsFileName(const std::string &outputType)
{
	if (outputType == "stream")
		return "streamEncoder.json";
	if (outputType == "record")
		return "recordEncoder.json";

	return "";
}

static bool AnyOutputActive()
{
	return obs_frontend_streaming_active() || obs_frontend_recording_active() || obs_frontend_replay_buffer_active();
}

/**
 * Gets the value of a "slot" from the selected persistent data realm.
 *
 * @requestField realm    | String | The data realm to select. `OBS_WEBSOCKET_DATA_REALM_GLOBAL` or `OBS_WEBSOCKET_DATA_REALM_PROFILE`
 * @requestField slotName | String | The name of the slot to retrieve data from
 *
 * @responseField slotValue | Any | Value associated with the slot. `null` if not set
 *
 * @requestType GetPersistentData
 * @complexity 2
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetPersistentData(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!(request.ValidateString("realm", statusCode, comment) && request.ValidateString("slotName", statusCode, comment)))
		return RequestResult::Error(statusCode, comment);

	std::string realm = request.RequestData["realm"];
	std::string slotName = request.RequestData["slotName"];

	std::string persistentDataPath;
	if (realm == "OBS_WEBSOCKET_DATA_REALM_GLOBAL")
		persistentDataPath = Utils::Obs::StringHelper::GetModuleConfigPath(GLOBAL_PERSISTENT_DATA_FILE_NAME);
	else if (realm == "OBS_WEBSOCKET_DATA_REALM_PROFILE")
		persistentDataPath = Utils::Obs::StringHelper::GetCurrentProfilePath() + "/obsWebSocketPersistentData.json";
	else
		return RequestResult::Error(RequestStatus::ResourceNotFound,
					    "You have specified an invalid persistent data realm.");

	json responseData;
	json persistentData;
	if (Utils::Json::GetJsonFileContent(persistentDataPath, persistentData) && persistentData.contains(slotName))
		responseData["slotValue"] = persistentData[slotName];
	else
		responseData["slotValue"] = nullptr;

	return RequestResult::Success(responseData);
}

/**
 * Sets the value of a "slot" from the selected persistent data realm.
 *
 * @requestField realm     | String | The data realm to select. `OBS_WEBSOCKET_DATA_REALM_GLOBAL` or `OBS_WEBSOCKET_DATA_REALM_PROFILE`
 * @requestField slotName  | String | The name of the slot to retrieve data from
 * @requestField slotValue | Any    | The value to apply to the slot
 *
 * @requestType SetPersistentData
 * @complexity 2
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetPersistentData(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!(request.ValidateString("realm", statusCode, comment) && request.ValidateString("slotName", statusCode, comment) &&
	      request.ValidateBasic("slotValue", statusCode, comment)))
		return RequestResult::Error(statusCode, comment);

	std::string realm = request.RequestData["realm"];
	std::string slotName = request.RequestData["slotName"];
	json slotValue = request.RequestData["slotValue"];

	std::string persistentDataPath;
	if (realm == "OBS_WEBSOCKET_DATA_REALM_GLOBAL")
		persistentDataPath = Utils::Obs::StringHelper::GetModuleConfigPath(GLOBAL_PERSISTENT_DATA_FILE_NAME);
	else if (realm == "OBS_WEBSOCKET_DATA_REALM_PROFILE")
		persistentDataPath = Utils::Obs::StringHelper::GetCurrentProfilePath() + "/obsWebSocketPersistentData.json";
	else
		return RequestResult::Error(RequestStatus::ResourceNotFound,
					    "You have specified an invalid persistent data realm.");

	json persistentData;
	Utils::Json::GetJsonFileContent(persistentDataPath, persistentData);
	persistentData[slotName] = slotValue;
	if (!Utils::Json::SetJsonFileContent(persistentDataPath, persistentData))
		return RequestResult::Error(RequestStatus::RequestProcessingFailed,
					    "Unable to write persistent data. No permissions?");

	return RequestResult::Success();
}

/**
 * Gets an array of all scene collections
 *
 * @responseField currentSceneCollectionName | String        | The name of the current scene collection
 * @responseField sceneCollections           | Array<String> | Array of all available scene collections
 *
 * @requestType GetSceneCollectionList
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetSceneCollectionList(const Request &)
{
	json responseData;
	responseData["currentSceneCollectionName"] = Utils::Obs::StringHelper::GetCurrentSceneCollection();
	responseData["sceneCollections"] = Utils::Obs::ArrayHelper::GetSceneCollectionList();
	return RequestResult::Success(responseData);
}

/**
 * Switches to a scene collection.
 *
 * Note: This will block until the collection has finished changing.
 *
 * @requestField sceneCollectionName | String | Name of the scene collection to switch to
 *
 * @requestType SetCurrentSceneCollection
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetCurrentSceneCollection(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("sceneCollectionName", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string sceneCollectionName = request.RequestData["sceneCollectionName"];

	auto sceneCollections = Utils::Obs::ArrayHelper::GetSceneCollectionList();
	if (std::find(sceneCollections.begin(), sceneCollections.end(), sceneCollectionName) == sceneCollections.end())
		return RequestResult::Error(RequestStatus::ResourceNotFound);

	std::string currentSceneCollectionName = Utils::Obs::StringHelper::GetCurrentSceneCollection();
	// Avoid queueing tasks if nothing will change
	if (currentSceneCollectionName != sceneCollectionName) {
		obs_queue_task(
			OBS_TASK_UI,
			[](void *param) { obs_frontend_set_current_scene_collection(static_cast<const char *>(param)); },
			(void *)sceneCollectionName.c_str(), true);
	}

	return RequestResult::Success();
}

/**
 * Creates a new scene collection, switching to it in the process.
 *
 * Note: This will block until the collection has finished changing.
 *
 * @requestField sceneCollectionName | String | Name for the new scene collection
 *
 * @requestType CreateSceneCollection
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::CreateSceneCollection(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("sceneCollectionName", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string sceneCollectionName = request.RequestData["sceneCollectionName"];

	auto sceneCollections = Utils::Obs::ArrayHelper::GetSceneCollectionList();
	if (std::find(sceneCollections.begin(), sceneCollections.end(), sceneCollectionName) != sceneCollections.end())
		return RequestResult::Error(RequestStatus::ResourceAlreadyExists);

	bool success = obs_frontend_add_scene_collection(sceneCollectionName.c_str());
	if (!success)
		return RequestResult::Error(RequestStatus::ResourceCreationFailed, "Failed to create the scene collection.");

	return RequestResult::Success();
}

/**
 * Gets an array of all profiles
 *
 * @responseField currentProfileName | String        | The name of the current profile
 * @responseField profiles           | Array<String> | Array of all available profiles
 *
 * @requestType GetProfileList
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetProfileList(const Request &)
{
	json responseData;
	responseData["currentProfileName"] = Utils::Obs::StringHelper::GetCurrentProfile();
	responseData["profiles"] = Utils::Obs::ArrayHelper::GetProfileList();
	return RequestResult::Success(responseData);
}

/**
 * Switches to a profile.
 *
 * @requestField profileName | String | Name of the profile to switch to
 *
 * @requestType SetCurrentProfile
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetCurrentProfile(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("profileName", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string profileName = request.RequestData["profileName"];

	auto profiles = Utils::Obs::ArrayHelper::GetProfileList();
	if (std::find(profiles.begin(), profiles.end(), profileName) == profiles.end())
		return RequestResult::Error(RequestStatus::ResourceNotFound);

	std::string currentProfileName = Utils::Obs::StringHelper::GetCurrentProfile();
	// Avoid queueing tasks if nothing will change
	if (currentProfileName != profileName) {
		obs_queue_task(
			OBS_TASK_UI, [](void *param) { obs_frontend_set_current_profile(static_cast<const char *>(param)); },
			(void *)profileName.c_str(), true);
	}

	return RequestResult::Success();
}

/**
 * Creates a new profile, switching to it in the process
 *
 * @requestField profileName | String | Name for the new profile
 *
 * @requestType CreateProfile
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::CreateProfile(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("profileName", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string profileName = request.RequestData["profileName"];

	auto profiles = Utils::Obs::ArrayHelper::GetProfileList();
	if (std::find(profiles.begin(), profiles.end(), profileName) != profiles.end())
		return RequestResult::Error(RequestStatus::ResourceAlreadyExists);

	obs_frontend_create_profile(profileName.c_str());

	return RequestResult::Success();
}

/**
 * Removes a profile. If the current profile is chosen, it will change to a different profile first.
 *
 * @requestField profileName | String | Name of the profile to remove
 *
 * @requestType RemoveProfile
 * @complexity 1
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::RemoveProfile(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("profileName", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string profileName = request.RequestData["profileName"];

	auto profiles = Utils::Obs::ArrayHelper::GetProfileList();
	if (std::find(profiles.begin(), profiles.end(), profileName) == profiles.end())
		return RequestResult::Error(RequestStatus::ResourceNotFound);

	if (profiles.size() < 2)
		return RequestResult::Error(RequestStatus::NotEnoughResources);

	obs_frontend_delete_profile(profileName.c_str());

	return RequestResult::Success();
}

/**
 * Gets a parameter from the current profile's configuration.
 *
 * @requestField parameterCategory | String | Category of the parameter to get
 * @requestField parameterName     | String | Name of the parameter to get
 *
 * @responseField parameterValue        | String | Value associated with the parameter. `null` if not set and no default
 * @responseField defaultParameterValue | String | Default value associated with the parameter. `null` if no default
 *
 * @requestType GetProfileParameter
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetProfileParameter(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!(request.ValidateString("parameterCategory", statusCode, comment) &&
	      request.ValidateString("parameterName", statusCode, comment)))
		return RequestResult::Error(statusCode, comment);

	std::string parameterCategory = request.RequestData["parameterCategory"];
	std::string parameterName = request.RequestData["parameterName"];

	config_t *profile = obs_frontend_get_profile_config();

	if (!profile)
		blog(LOG_ERROR, "[RequestHandler::GetProfileParameter] Profile is invalid.");

	json responseData;
	if (config_has_default_value(profile, parameterCategory.c_str(), parameterName.c_str())) {
		responseData["parameterValue"] = config_get_string(profile, parameterCategory.c_str(), parameterName.c_str());
		responseData["defaultParameterValue"] =
			config_get_default_string(profile, parameterCategory.c_str(), parameterName.c_str());
	} else if (config_has_user_value(profile, parameterCategory.c_str(), parameterName.c_str())) {
		responseData["parameterValue"] = config_get_string(profile, parameterCategory.c_str(), parameterName.c_str());
		responseData["defaultParameterValue"] = nullptr;
	} else {
		responseData["parameterValue"] = nullptr;
		responseData["defaultParameterValue"] = nullptr;
	}

	return RequestResult::Success(responseData);
}

/**
 * Sets the value of a parameter in the current profile's configuration.
 *
 * @requestField parameterCategory | String | Category of the parameter to set
 * @requestField parameterName     | String | Name of the parameter to set
 * @requestField parameterValue    | String | Value of the parameter to set. Use `null` to delete
 *
 * @requestType SetProfileParameter
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetProfileParameter(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!(request.ValidateString("parameterCategory", statusCode, comment) &&
	      request.ValidateString("parameterName", statusCode, comment)))
		return RequestResult::Error(statusCode, comment);

	std::string parameterCategory = request.RequestData["parameterCategory"];
	std::string parameterName = request.RequestData["parameterName"];

	config_t *profile = obs_frontend_get_profile_config();

	// Using check helpers here would just make the logic more complicated
	if (!request.RequestData.contains("parameterValue") || request.RequestData["parameterValue"].is_null()) {
		if (!config_remove_value(profile, parameterCategory.c_str(), parameterName.c_str()))
			return RequestResult::Error(RequestStatus::ResourceNotFound,
						    "There are no existing instances of that profile parameter.");
	} else if (request.RequestData["parameterValue"].is_string()) {
		std::string parameterValue = request.RequestData["parameterValue"];
		config_set_string(profile, parameterCategory.c_str(), parameterName.c_str(), parameterValue.c_str());
	} else {
		return RequestResult::Error(RequestStatus::InvalidRequestFieldType, "The field `parameterValue` must be a string.");
	}

	config_save(profile);

	return RequestResult::Success();
}

/**
 * Gets an array of all encoder kinds in OBS.
 *
 * Encoder Types:
 *
 * - `OBS_ENCODER_AUDIO`
 * - `OBS_ENCODER_VIDEO`
 *
 * @requestField ?encoderType       | String  | Restrict the array to encoders of the specified type | All encoder types included
 * @requestField ?includeDeprecated | Boolean | Whether to include deprecated encoders                | false
 *
 * @responseField encoderKinds | Array<Object> | Array of encoders
 *
 * @requestType GetEncoderKindList
 * @complexity 3
 * @rpcVersion -1
 * @initialVersion 5.8.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetEncoderKindList(const Request &request)
{
	bool filterType = false;
	enum obs_encoder_type requestedType = OBS_ENCODER_AUDIO;
	bool includeDeprecated = false;

	RequestStatus::RequestStatus statusCode;
	std::string comment;

	if (request.Contains("encoderType")) {
		if (!request.ValidateOptionalString("encoderType", statusCode, comment))
			return RequestResult::Error(statusCode, comment);

		std::string encoderType = request.RequestData["encoderType"];
		if (!GetEncoderTypeFromString(encoderType, requestedType))
			return RequestResult::Error(RequestStatus::InvalidRequestField,
						    "The field `encoderType` has an invalid value.");

		filterType = true;
	}

	if (request.Contains("includeDeprecated")) {
		if (!request.ValidateOptionalBoolean("includeDeprecated", statusCode, comment))
			return RequestResult::Error(statusCode, comment);

		includeDeprecated = request.RequestData["includeDeprecated"];
	}

	json encoderKinds = json::array();

	size_t idx = 0;
	const char *encoderKind;
	while (obs_enum_encoder_types(idx++, &encoderKind)) {
		enum obs_encoder_type encoderType = obs_get_encoder_type(encoderKind);
		uint32_t encoderCaps = obs_get_encoder_caps(encoderKind);

		if (filterType && encoderType != requestedType)
			continue;
		if (!includeDeprecated && (encoderCaps & OBS_ENCODER_CAP_DEPRECATED))
			continue;

		json encoder;
		encoder["encoderKind"] = encoderKind;
		encoder["encoderDisplayName"] = StringOrNull(obs_encoder_get_display_name(encoderKind));
		encoder["encoderType"] = GetEncoderTypeString(encoderType);
		encoder["encoderCodec"] = StringOrNull(obs_get_encoder_codec(encoderKind));
		encoder["encoderCaps"] = GetEncoderCapsJson(encoderCaps);
		encoderKinds.push_back(encoder);
	}

	json responseData;
	responseData["encoderKinds"] = encoderKinds;
	return RequestResult::Success(responseData);
}

/**
 * Gets the defaults and property metadata for an encoder kind.
 *
 * @requestField encoderKind | String | Encoder kind to inspect
 *
 * @responseField encoderKind            | String        | Encoder kind
 * @responseField encoderDisplayName     | String        | Display name of the encoder
 * @responseField encoderType            | String        | Encoder type
 * @responseField encoderCodec           | String        | Encoder codec
 * @responseField encoderCaps            | Object        | Encoder capability flags
 * @responseField encoderDefaultSettings | Object        | Default settings for the encoder
 * @responseField encoderProperties      | Array<Object> | Encoder property metadata
 *
 * @requestType GetEncoderProperties
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.8.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetEncoderProperties(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("encoderKind", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string encoderKind = request.RequestData["encoderKind"];
	if (!EncoderKindExists(encoderKind))
		return RequestResult::Error(RequestStatus::ResourceNotFound, "No encoder was found by that kind.");

	json responseData;
	responseData["encoderKind"] = encoderKind;
	responseData["encoderDisplayName"] = StringOrNull(obs_encoder_get_display_name(encoderKind.c_str()));
	responseData["encoderType"] = GetEncoderTypeString(obs_get_encoder_type(encoderKind.c_str()));
	responseData["encoderCodec"] = StringOrNull(obs_get_encoder_codec(encoderKind.c_str()));
	responseData["encoderCaps"] = GetEncoderCapsJson(obs_get_encoder_caps(encoderKind.c_str()));

	OBSDataAutoRelease defaults = obs_encoder_defaults(encoderKind.c_str());
	responseData["encoderDefaultSettings"] = Utils::Json::ObsDataToJson(defaults, true);

	OBSPropertiesAutoDestroy properties = obs_get_encoder_properties(encoderKind.c_str());
	responseData["encoderProperties"] = GetPropertiesJson(properties);

	return RequestResult::Success(responseData);
}

/**
 * Gets the current profile settings for a stream or recording encoder.
 *
 * Output types:
 *
 * - `stream` - Reads `streamEncoder.json`
 * - `record` - Reads `recordEncoder.json`
 *
 * @requestField outputType | String | Output type to inspect
 *
 * @responseField outputType       | String | Output type
 * @responseField encoderSettings  | Object | Saved profile encoder settings
 * @responseField encoderFileName  | String | Profile file name used for the settings
 *
 * @requestType GetProfileOutputEncoderSettings
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.8.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetProfileOutputEncoderSettings(const Request &request)
{
	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("outputType", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string outputType = request.RequestData["outputType"];
	std::string fileName = GetProfileOutputEncoderSettingsFileName(outputType);
	if (fileName.empty())
		return RequestResult::Error(RequestStatus::InvalidRequestField,
					    "The field `outputType` has an invalid value.");

	std::string settingsPath = Utils::Obs::StringHelper::GetCurrentProfilePath() + "/" + fileName;
	json encoderSettings = json::object();

	if (std::filesystem::exists(std::filesystem::u8path(settingsPath))) {
		if (!Utils::Json::GetJsonFileContent(settingsPath, encoderSettings))
			return RequestResult::Error(RequestStatus::RequestProcessingFailed,
						    "Failed to read the profile encoder settings file.");

		if (!encoderSettings.is_object())
			return RequestResult::Error(RequestStatus::RequestProcessingFailed,
						    "The profile encoder settings file does not contain a JSON object.");
	}

	json responseData;
	responseData["outputType"] = outputType;
	responseData["encoderSettings"] = encoderSettings;
	responseData["encoderFileName"] = fileName;
	return RequestResult::Success(responseData);
}

/**
 * Sets the current profile settings for a stream or recording encoder.
 *
 * Output types:
 *
 * - `stream` - Writes `streamEncoder.json`
 * - `record` - Writes `recordEncoder.json`
 *
 * Note: This request is blocked while any stream, recording, or replay buffer output is active.
 *
 * @requestField outputType       | String | Output type to update
 * @requestField encoderSettings  | Object | Saved profile encoder settings
 *
 * @requestType SetProfileOutputEncoderSettings
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.8.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetProfileOutputEncoderSettings(const Request &request)
{
	if (AnyOutputActive())
		return RequestResult::Error(RequestStatus::OutputRunning,
					    "You cannot change profile encoder settings while an output is active.");

	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!(request.ValidateString("outputType", statusCode, comment) &&
	      request.ValidateObject("encoderSettings", statusCode, comment, true)))
		return RequestResult::Error(statusCode, comment);

	std::string outputType = request.RequestData["outputType"];
	std::string fileName = GetProfileOutputEncoderSettingsFileName(outputType);
	if (fileName.empty())
		return RequestResult::Error(RequestStatus::InvalidRequestField,
					    "The field `outputType` has an invalid value.");

	std::string settingsPath = Utils::Obs::StringHelper::GetCurrentProfilePath() + "/" + fileName;
	if (!Utils::Json::SetJsonFileContent(settingsPath, request.RequestData["encoderSettings"]))
		return RequestResult::Error(RequestStatus::RequestProcessingFailed,
					    "Failed to write the profile encoder settings file.");

	return RequestResult::Success();
}

/**
 * Gets the current video settings.
 *
 * Note: To get the true FPS value, divide the FPS numerator by the FPS denominator. Example: `60000/1001`
 *
 * @responseField fpsNumerator   | Number | Numerator of the fractional FPS value
 * @responseField fpsDenominator | Number | Denominator of the fractional FPS value
 * @responseField baseWidth      | Number | Width of the base (canvas) resolution in pixels
 * @responseField baseHeight     | Number | Height of the base (canvas) resolution in pixels
 * @responseField outputWidth    | Number | Width of the output resolution in pixels
 * @responseField outputHeight   | Number | Height of the output resolution in pixels
 *
 * @requestType GetVideoSettings
 * @complexity 2
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetVideoSettings(const Request &)
{
	OBSCanvasAutoRelease mainCanvas = obs_get_main_canvas();
	if (!mainCanvas)
		return RequestResult::Error(RequestStatus::RequestProcessingFailed, "Unable to get internal main OBS canvas.");

	json responseData = Utils::Obs::ObjectHelper::GetCanvasVideoSettings(mainCanvas);

	return RequestResult::Success(responseData);
}

/**
 * Sets the current video settings.
 *
 * Note: Fields must be specified in pairs. For example, you cannot set only `baseWidth` without needing to specify `baseHeight`.
 *
 * @requestField ?fpsNumerator   | Number | Numerator of the fractional FPS value            | >= 1          | Not changed
 * @requestField ?fpsDenominator | Number | Denominator of the fractional FPS value          | >= 1          | Not changed
 * @requestField ?baseWidth      | Number | Width of the base (canvas) resolution in pixels  | >= 1, <= 4096 | Not changed
 * @requestField ?baseHeight     | Number | Height of the base (canvas) resolution in pixels | >= 1, <= 4096 | Not changed
 * @requestField ?outputWidth    | Number | Width of the output resolution in pixels         | >= 1, <= 4096 | Not changed
 * @requestField ?outputHeight   | Number | Height of the output resolution in pixels        | >= 1, <= 4096 | Not changed
 *
 * @requestType SetVideoSettings
 * @complexity 2
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetVideoSettings(const Request &request)
{
	if (obs_video_active())
		return RequestResult::Error(RequestStatus::OutputRunning,
					    "Video settings cannot be changed while an output is active.");

	RequestStatus::RequestStatus statusCode = RequestStatus::NoError;
	std::string comment;
	bool changeFps = (request.Contains("fpsNumerator") && request.Contains("fpsDenominator"));
	if (changeFps && !(request.ValidateOptionalNumber("fpsNumerator", statusCode, comment, 1) &&
			   request.ValidateOptionalNumber("fpsDenominator", statusCode, comment, 1)))
		return RequestResult::Error(statusCode, comment);

	bool changeBaseRes = (request.Contains("baseWidth") && request.Contains("baseHeight"));
	if (changeBaseRes && !(request.ValidateOptionalNumber("baseWidth", statusCode, comment, 8, 4096) &&
			       request.ValidateOptionalNumber("baseHeight", statusCode, comment, 8, 4096)))
		return RequestResult::Error(statusCode, comment);

	bool changeOutputRes = (request.Contains("outputWidth") && request.Contains("outputHeight"));
	if (changeOutputRes && !(request.ValidateOptionalNumber("outputWidth", statusCode, comment, 8, 4096) &&
				 request.ValidateOptionalNumber("outputHeight", statusCode, comment, 8, 4096)))
		return RequestResult::Error(statusCode, comment);

	config_t *config = obs_frontend_get_profile_config();

	if (changeFps) {
		config_set_uint(config, "Video", "FPSType", 2);
		config_set_uint(config, "Video", "FPSNum", request.RequestData["fpsNumerator"]);
		config_set_uint(config, "Video", "FPSDen", request.RequestData["fpsDenominator"]);
	}

	if (changeBaseRes) {
		config_set_uint(config, "Video", "BaseCX", request.RequestData["baseWidth"]);
		config_set_uint(config, "Video", "BaseCY", request.RequestData["baseHeight"]);
	}

	if (changeOutputRes) {
		config_set_uint(config, "Video", "OutputCX", request.RequestData["outputWidth"]);
		config_set_uint(config, "Video", "OutputCY", request.RequestData["outputHeight"]);
	}

	if (changeFps || changeBaseRes || changeOutputRes) {
		config_save_safe(config, "tmp", nullptr);
		obs_frontend_reset_video();
		return RequestResult::Success();
	}

	return RequestResult::Error(RequestStatus::MissingRequestField, "You must specify at least one video-changing pair.");
}

/**
 * Gets the current stream service settings (stream destination).
 *
 * @responseField streamServiceType     | String | Stream service type, like `rtmp_custom` or `rtmp_common`
 * @responseField streamServiceSettings | Object | Stream service settings
 *
 * @requestType GetStreamServiceSettings
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::GetStreamServiceSettings(const Request &)
{
	json responseData;

	OBSService service = obs_frontend_get_streaming_service();
	responseData["streamServiceType"] = obs_service_get_type(service);
	OBSDataAutoRelease serviceSettings = obs_service_get_settings(service);
	responseData["streamServiceSettings"] = Utils::Json::ObsDataToJson(serviceSettings, true);

	return RequestResult::Success(responseData);
}

/**
 * Sets the current stream service settings (stream destination).
 *
 * Note: Simple RTMP settings can be set with type `rtmp_custom` and the settings fields `server` and `key`.
 *
 * @requestField streamServiceType     | String | Type of stream service to apply. Example: `rtmp_common` or `rtmp_custom`
 * @requestField streamServiceSettings | Object | Settings to apply to the service
 *
 * @requestType SetStreamServiceSettings
 * @complexity 4
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @category config
 * @api requests
 */
RequestResult RequestHandler::SetStreamServiceSettings(const Request &request)
{
	if (obs_frontend_streaming_active())
		return RequestResult::Error(RequestStatus::OutputRunning,
					    "You cannot change stream service settings while streaming.");

	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!(request.ValidateString("streamServiceType", statusCode, comment) &&
	      request.ValidateObject("streamServiceSettings", statusCode, comment)))
		return RequestResult::Error(statusCode, comment);

	OBSService currentStreamService = obs_frontend_get_streaming_service();

	std::string streamServiceType = obs_service_get_type(currentStreamService);
	std::string requestedStreamServiceType = request.RequestData["streamServiceType"];
	OBSDataAutoRelease requestedStreamServiceSettings =
		Utils::Json::JsonToObsData(request.RequestData["streamServiceSettings"]);

	// Don't create a new service if the current service is the same type.
	if (streamServiceType == requestedStreamServiceType) {
		OBSDataAutoRelease currentStreamServiceSettings = obs_service_get_settings(currentStreamService);

		// TODO: Add `overlay` field
		OBSDataAutoRelease newStreamServiceSettings = obs_data_create();
		obs_data_apply(newStreamServiceSettings, currentStreamServiceSettings);
		obs_data_apply(newStreamServiceSettings, requestedStreamServiceSettings);

		obs_service_update(currentStreamService, newStreamServiceSettings);
	} else {
		OBSServiceAutoRelease newStreamService = obs_service_create(requestedStreamServiceType.c_str(),
									    "obs_websocket_custom_service",
									    requestedStreamServiceSettings, nullptr);
		// TODO: Check service type here, instead of relying on service creation to fail.
		if (!newStreamService)
			return RequestResult::Error(
				RequestStatus::ResourceCreationFailed,
				"Failed to create the stream service with the requested streamServiceType. It may be an invalid type.");

		obs_frontend_set_streaming_service(newStreamService);
	}

	obs_frontend_save_streaming_service();

	return RequestResult::Success();
}

/**
 * Gets the current directory that the record output is set to.
 *
 * @responseField recordDirectory | String | Output directory
 *
 * @requestType GetRecordDirectory
 * @complexity 2
 * @rpcVersion -1
 * @initialVersion 5.0.0
 * @api requests
 * @category config
 */
RequestResult RequestHandler::GetRecordDirectory(const Request &)
{
	json responseData;
	responseData["recordDirectory"] = Utils::Obs::StringHelper::GetCurrentRecordOutputPath();

	return RequestResult::Success(responseData);
}

/**
 * Sets the current directory that the record output writes files to.
 *
 * @requestField recordDirectory | String | Output directory
 *
 * @requestType SetRecordDirectory
 * @complexity 2
 * @rpcVersion -1
 * @initialVersion 5.3.0
 * @api requests
 * @category config
 */
RequestResult RequestHandler::SetRecordDirectory(const Request &request)
{
	if (obs_frontend_recording_active())
		return RequestResult::Error(RequestStatus::OutputRunning);

	RequestStatus::RequestStatus statusCode;
	std::string comment;
	if (!request.ValidateString("recordDirectory", statusCode, comment))
		return RequestResult::Error(statusCode, comment);

	std::string recordDirectory = request.RequestData["recordDirectory"];

	config_t *config = obs_frontend_get_profile_config();
	config_set_string(config, "AdvOut", "RecFilePath", recordDirectory.c_str());
	config_set_string(config, "SimpleOutput", "FilePath", recordDirectory.c_str());
	config_save(config);

	return RequestResult::Success();
}
