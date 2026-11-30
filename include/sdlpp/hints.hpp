#ifndef SDLPP_HINTS_HPP
#define SDLPP_HINTS_HPP

#include <SDL3/SDL_hints.h>
#include <concepts>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>
#include <utility>
#include "detail/string.hpp"
#include "std/list.hpp"
#include "std/string.hpp"
#include "error.hpp"

namespace sdl
{
template<
    typename Name>
[[nodiscard]]
std::optional<sdl::string>
get_hint(
    Name &&name)
requires
    detail::string::as_c<Name>
{
  auto value{SDL_GetHint(detail::string::get_c(std::forward<Name>(name)))};
  if (!value)
    return std::nullopt;

  return std::optional<sdl::string>{std::in_place, value};
}

template<
    typename Name>
[[nodiscard]]
std::optional<bool>
get_hint_as_bool(
    Name &&name)
noexcept
requires
    detail::string::as_c<Name>
{
  auto value{SDL_GetHint(detail::string::get_c(std::forward<Name>(name)))};
  if (!value)
    return std::nullopt;
  if (!*value)
    return std::nullopt;

  return std::optional<bool>{std::in_place, SDL_GetStringBoolean(value, false)};
}


template<
    typename Name>
[[nodiscard]]
bool
reset_hint(
    Name &&name)
requires
    detail::string::as_c<Name>
{ return SDL_ResetHint(detail::string::get_c(std::forward<Name>(name))); }

inline
void
reset_hints()
noexcept
{ SDL_ResetHints(); }


template<
    typename Name,
    typename Value>
[[nodiscard]]
bool
set_hint(
    Name  &&name,
    Value &&value)
noexcept
requires
    detail::string::as_c<Name >
 && detail::string::as_c<Value>
{
  return SDL_SetHint(
      detail::string::get_c(std::forward<Name >(name )),
      detail::string::get_c(std::forward<Value>(value)));
}


enum class hint_priority
  : std::underlying_type_t<SDL_HintPriority>
{
  baseline = SDL_HINT_DEFAULT,
  normal   = SDL_HINT_NORMAL,
  override = SDL_HINT_OVERRIDE,
};

template<
    typename Name,
    typename Value>
[[nodiscard]]
bool
set_hint_with_priority(
    Name        &&name,
    Value       &&value,
    hint_priority prio)
requires
    detail::string::as_c<Name >
 && detail::string::as_c<Value>
{
  return SDL_SetHintWithPriority(
      detail::string::get_c(std::forward<Name >(name )),
      detail::string::get_c(std::forward<Value>(value)),
      static_cast<SDL_HintPriority>(prio));
}


template<
    typename Fn>
requires std::invocable<
    Fn         &,
    char const *,
    char const *,
    char const *>
class hint_observer
{
private:
  sdl::string              m_name;
  [[no_unique_address]] Fn m_fn;

private:
  static
  void SDLCALL
  s_callback(
      void       *userdata,
      char const *name,
      char const *old_value,
      char const *new_value)
  {
    try
    {
      std::invoke(
          static_cast<hint_observer *>(userdata)->m_fn,
          name,
          old_value,
          new_value);
    }
    catch (...)
    { std::terminate(); }
  }

public:
  template<
      typename Name,
      typename F>
  hint_observer(
      Name &&name,
      F    &&fn)
  requires
      detail::string::as_c<Name>
   && std::constructible_from<
          Fn,
          F &&>
    : m_name{std::forward<Name>(name)}
    , m_fn  {std::forward<F   >(fn)}
  {
    if (!SDL_AddHintCallback(
        this->m_name.c_str(),
        &s_callback,
        static_cast<void *>(this)))
      throw sdl::error{};
  }

  hint_observer(hint_observer const &) = delete;
  hint_observer(hint_observer &&)      = delete;

  hint_observer &operator=(hint_observer const &) = delete;
  hint_observer &operator=(hint_observer &&)      = delete;

  ~hint_observer()
  noexcept
  {
    SDL_RemoveHintCallback(
        this->m_name.c_str(),
        &s_callback,
        static_cast<void *>(this));
  }
};

template<
    typename Name,
    typename Fn>
hint_observer(
    Name &&,
    Fn   &&)
-> hint_observer<std::decay_t<Fn>>;


template<
    typename Name,
    typename Fn>
[[nodiscard]]
auto
observe_hint(
    Name &&name,
    Fn   &&fn)
{
  return hint_observer<std::decay_t<Fn>>{
      std::forward<Name>(name),
      std::forward<Fn  >(fn  )};
}


namespace detail::hints
{
template<
    typename Fn>
inline sdl::list<std::decay_t<Fn>> callbacks
{};

template<
    typename Fn>
inline std::mutex mutex
{};


template<
    typename Fn>
void SDLCALL
callback(
    void       *userdata,
    char const *name,
    char const *old_value,
    char const *new_value)
noexcept
{
  try
  {
    std::invoke(
        *static_cast<std::decay_t<Fn> *>(userdata),
        name,
        old_value,
        new_value);
  }
  catch (...)
  { std::terminate(); }
}

} // namespace detail::hint

template<
    typename Name,
    typename Fn>
void
observe_hint_permanently(
    Name &&name,
    Fn   &&fn)
requires
    detail::string::as_c<Name>
 && std::constructible_from<
        std::decay_t<Fn>,
        Fn &&>
 && std::invocable<
        std::decay_t<Fn> &,
        char const *, char const *, char const *>
{
  using decayed_fn = std::decay_t<Fn>;
  using iterator   = decltype(detail::hints::callbacks<decayed_fn>)::iterator;

  auto    &callbacks{detail::hints::callbacks<decayed_fn>};
  auto    &mutex    {detail::hints::mutex    <decayed_fn>};
  iterator it;

  { std::lock_guard lock{mutex};
    it = callbacks.emplace(
        callbacks.end(),
        std::forward<Fn>(fn));
  }

  if (!SDL_AddHintCallback(
      detail::string::get_c(std::forward<Name>(name)),
      &detail::hints::callback<decayed_fn>,
      std::addressof(*it)))
  {
    sdl::error err{};

    { std::lock_guard lock{mutex};
      callbacks.erase(it);
    }

    throw err;
  }
}


namespace hint
{
inline constexpr auto allow_alt_tab_while_grabbed            {SDL_HINT_ALLOW_ALT_TAB_WHILE_GRABBED};
inline constexpr auto android_allow_recreate_activity        {SDL_HINT_ANDROID_ALLOW_RECREATE_ACTIVITY};
inline constexpr auto android_block_on_pause                 {SDL_HINT_ANDROID_BLOCK_ON_PAUSE};
inline constexpr auto android_low_latency_audio              {SDL_HINT_ANDROID_LOW_LATENCY_AUDIO};
inline constexpr auto android_trap_back_button               {SDL_HINT_ANDROID_TRAP_BACK_BUTTON};
inline constexpr auto app_id                                 {SDL_HINT_APP_ID};
inline constexpr auto app_name                               {SDL_HINT_APP_NAME};
inline constexpr auto apple_tv_controller_ui_events          {SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS};
inline constexpr auto apple_tv_remote_allow_rotation         {SDL_HINT_APPLE_TV_REMOTE_ALLOW_ROTATION};
inline constexpr auto assert                                 {SDL_HINT_ASSERT};
inline constexpr auto audio_alsa_default_device              {SDL_HINT_AUDIO_ALSA_DEFAULT_DEVICE};
inline constexpr auto audio_alsa_default_playback_device     {SDL_HINT_AUDIO_ALSA_DEFAULT_PLAYBACK_DEVICE};
inline constexpr auto audio_alsa_default_recording_device    {SDL_HINT_AUDIO_ALSA_DEFAULT_RECORDING_DEVICE};
inline constexpr auto audio_category                         {SDL_HINT_AUDIO_CATEGORY};
inline constexpr auto audio_channels                         {SDL_HINT_AUDIO_CHANNELS};
inline constexpr auto audio_device_app_icon_name             {SDL_HINT_AUDIO_DEVICE_APP_ICON_NAME};
inline constexpr auto audio_device_raw_stream                {SDL_HINT_AUDIO_DEVICE_RAW_STREAM};
inline constexpr auto audio_device_sample_frames             {SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES};
inline constexpr auto audio_device_stream_name               {SDL_HINT_AUDIO_DEVICE_STREAM_NAME};
inline constexpr auto audio_device_stream_role               {SDL_HINT_AUDIO_DEVICE_STREAM_ROLE};
inline constexpr auto audio_disk_input_file                  {SDL_HINT_AUDIO_DISK_INPUT_FILE};
inline constexpr auto audio_disk_output_file                 {SDL_HINT_AUDIO_DISK_OUTPUT_FILE};
inline constexpr auto audio_disk_timescale                   {SDL_HINT_AUDIO_DISK_TIMESCALE};
inline constexpr auto audio_driver                           {SDL_HINT_AUDIO_DRIVER};
inline constexpr auto audio_dummy_timescale                  {SDL_HINT_AUDIO_DUMMY_TIMESCALE};
inline constexpr auto audio_format                           {SDL_HINT_AUDIO_FORMAT};
inline constexpr auto audio_frequency                        {SDL_HINT_AUDIO_FREQUENCY};
inline constexpr auto audio_include_monitors                 {SDL_HINT_AUDIO_INCLUDE_MONITORS};
inline constexpr auto auto_update_joysticks                  {SDL_HINT_AUTO_UPDATE_JOYSTICKS};
inline constexpr auto auto_update_sensors                    {SDL_HINT_AUTO_UPDATE_SENSORS};
inline constexpr auto bmp_save_legacy_format                 {SDL_HINT_BMP_SAVE_LEGACY_FORMAT};
inline constexpr auto camera_driver                          {SDL_HINT_CAMERA_DRIVER};
inline constexpr auto cpu_feature_mask                       {SDL_HINT_CPU_FEATURE_MASK};
inline constexpr auto display_usable_bounds                  {SDL_HINT_DISPLAY_USABLE_BOUNDS};
inline constexpr auto egl_library                            {SDL_HINT_EGL_LIBRARY};
inline constexpr auto emscripten_asyncify                    {SDL_HINT_EMSCRIPTEN_ASYNCIFY};
inline constexpr auto emscripten_canvas_selector             {SDL_HINT_EMSCRIPTEN_CANVAS_SELECTOR};
inline constexpr auto emscripten_keyboard_element            {SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT};
inline constexpr auto enable_screen_keyboard                 {SDL_HINT_ENABLE_SCREEN_KEYBOARD};
inline constexpr auto enable_steam_screen_keyboard           {SDL_HINT_ENABLE_STEAM_SCREEN_KEYBOARD};
inline constexpr auto evdev_devices                          {SDL_HINT_EVDEV_DEVICES};
inline constexpr auto event_logging                          {SDL_HINT_EVENT_LOGGING};
inline constexpr auto file_dialog_driver                     {SDL_HINT_FILE_DIALOG_DRIVER};
inline constexpr auto force_raisewindow                      {SDL_HINT_FORCE_RAISEWINDOW};
inline constexpr auto framebuffer_acceleration               {SDL_HINT_FRAMEBUFFER_ACCELERATION};
inline constexpr auto gamecontroller_ignore_devices          {SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES};
inline constexpr auto gamecontroller_ignore_devices_except   {SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT};
inline constexpr auto gamecontroller_sensor_fusion           {SDL_HINT_GAMECONTROLLER_SENSOR_FUSION};
inline constexpr auto gamecontrollerconfig                   {SDL_HINT_GAMECONTROLLERCONFIG};
inline constexpr auto gamecontrollerconfig_file              {SDL_HINT_GAMECONTROLLERCONFIG_FILE};
inline constexpr auto gamecontrollertype                     {SDL_HINT_GAMECONTROLLERTYPE};
inline constexpr auto gdk_textinput_default_text             {SDL_HINT_GDK_TEXTINPUT_DEFAULT_TEXT};
inline constexpr auto gdk_textinput_description              {SDL_HINT_GDK_TEXTINPUT_DESCRIPTION};
inline constexpr auto gdk_textinput_max_length               {SDL_HINT_GDK_TEXTINPUT_MAX_LENGTH};
inline constexpr auto gdk_textinput_scope                    {SDL_HINT_GDK_TEXTINPUT_SCOPE};
inline constexpr auto gdk_textinput_title                    {SDL_HINT_GDK_TEXTINPUT_TITLE};
inline constexpr auto gpu_driver                             {SDL_HINT_GPU_DRIVER};
inline constexpr auto hidapi_enumerate_only_controllers      {SDL_HINT_HIDAPI_ENUMERATE_ONLY_CONTROLLERS};
inline constexpr auto hidapi_ignore_devices                  {SDL_HINT_HIDAPI_IGNORE_DEVICES};
inline constexpr auto hidapi_libusb                          {SDL_HINT_HIDAPI_LIBUSB};
inline constexpr auto hidapi_libusb_gamecube                 {SDL_HINT_HIDAPI_LIBUSB_GAMECUBE};
inline constexpr auto hidapi_libusb_whitelist                {SDL_HINT_HIDAPI_LIBUSB_WHITELIST};
inline constexpr auto hidapi_udev                            {SDL_HINT_HIDAPI_UDEV};
inline constexpr auto ime_implemented_ui                     {SDL_HINT_IME_IMPLEMENTED_UI};
inline constexpr auto invalid_param_checks                   {SDL_HINT_INVALID_PARAM_CHECKS};
inline constexpr auto ios_hide_home_indicator                {SDL_HINT_IOS_HIDE_HOME_INDICATOR};
inline constexpr auto joystick_allow_background_events       {SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS};
inline constexpr auto joystick_arcadestick_devices           {SDL_HINT_JOYSTICK_ARCADESTICK_DEVICES};
inline constexpr auto joystick_arcadestick_devices_excluded  {SDL_HINT_JOYSTICK_ARCADESTICK_DEVICES_EXCLUDED};
inline constexpr auto joystick_blacklist_devices             {SDL_HINT_JOYSTICK_BLACKLIST_DEVICES};
inline constexpr auto joystick_blacklist_devices_excluded    {SDL_HINT_JOYSTICK_BLACKLIST_DEVICES_EXCLUDED};
inline constexpr auto joystick_device                        {SDL_HINT_JOYSTICK_DEVICE};
inline constexpr auto joystick_directinput                   {SDL_HINT_JOYSTICK_DIRECTINPUT};
inline constexpr auto joystick_enhanced_reports              {SDL_HINT_JOYSTICK_ENHANCED_REPORTS};
inline constexpr auto joystick_flightstick_devices           {SDL_HINT_JOYSTICK_FLIGHTSTICK_DEVICES};
inline constexpr auto joystick_flightstick_devices_excluded  {SDL_HINT_JOYSTICK_FLIGHTSTICK_DEVICES_EXCLUDED};
inline constexpr auto joystick_gamecube_devices              {SDL_HINT_JOYSTICK_GAMECUBE_DEVICES};
inline constexpr auto joystick_gamecube_devices_excluded     {SDL_HINT_JOYSTICK_GAMECUBE_DEVICES_EXCLUDED};
inline constexpr auto joystick_gameinput                     {SDL_HINT_JOYSTICK_GAMEINPUT};
inline constexpr auto joystick_gameinput_raw                 {SDL_HINT_JOYSTICK_GAMEINPUT_RAW};
inline constexpr auto joystick_haptic_axes                   {SDL_HINT_JOYSTICK_HAPTIC_AXES};
inline constexpr auto joystick_hidapi                        {SDL_HINT_JOYSTICK_HIDAPI};
inline constexpr auto joystick_hidapi_8bitdo                 {SDL_HINT_JOYSTICK_HIDAPI_8BITDO};
inline constexpr auto joystick_hidapi_combine_joy_cons       {SDL_HINT_JOYSTICK_HIDAPI_COMBINE_JOY_CONS};
inline constexpr auto joystick_hidapi_flydigi                {SDL_HINT_JOYSTICK_HIDAPI_FLYDIGI};
inline constexpr auto joystick_hidapi_gamecube               {SDL_HINT_JOYSTICK_HIDAPI_GAMECUBE};
inline constexpr auto joystick_hidapi_gamecube_rumble_brake  {SDL_HINT_JOYSTICK_HIDAPI_GAMECUBE_RUMBLE_BRAKE};
inline constexpr auto joystick_hidapi_gip                    {SDL_HINT_JOYSTICK_HIDAPI_GIP};
inline constexpr auto joystick_hidapi_gip_reset_for_metadata {SDL_HINT_JOYSTICK_HIDAPI_GIP_RESET_FOR_METADATA};
inline constexpr auto joystick_hidapi_joy_cons               {SDL_HINT_JOYSTICK_HIDAPI_JOY_CONS};
inline constexpr auto joystick_hidapi_joycon_home_led        {SDL_HINT_JOYSTICK_HIDAPI_JOYCON_HOME_LED};
inline constexpr auto joystick_hidapi_lg4ff                  {SDL_HINT_JOYSTICK_HIDAPI_LG4FF};
inline constexpr auto joystick_hidapi_luna                   {SDL_HINT_JOYSTICK_HIDAPI_LUNA};
inline constexpr auto joystick_hidapi_nintendo_classic       {SDL_HINT_JOYSTICK_HIDAPI_NINTENDO_CLASSIC};
inline constexpr auto joystick_hidapi_ps3                    {SDL_HINT_JOYSTICK_HIDAPI_PS3};
inline constexpr auto joystick_hidapi_ps3_sixaxis_driver     {SDL_HINT_JOYSTICK_HIDAPI_PS3_SIXAXIS_DRIVER};
inline constexpr auto joystick_hidapi_ps4                    {SDL_HINT_JOYSTICK_HIDAPI_PS4};
inline constexpr auto joystick_hidapi_ps4_report_interval    {SDL_HINT_JOYSTICK_HIDAPI_PS4_REPORT_INTERVAL};
inline constexpr auto joystick_hidapi_ps5                    {SDL_HINT_JOYSTICK_HIDAPI_PS5};
inline constexpr auto joystick_hidapi_ps5_player_led         {SDL_HINT_JOYSTICK_HIDAPI_PS5_PLAYER_LED};
inline constexpr auto joystick_hidapi_shield                 {SDL_HINT_JOYSTICK_HIDAPI_SHIELD};
inline constexpr auto joystick_hidapi_sinput                 {SDL_HINT_JOYSTICK_HIDAPI_SINPUT};
inline constexpr auto joystick_hidapi_stadia                 {SDL_HINT_JOYSTICK_HIDAPI_STADIA};
inline constexpr auto joystick_hidapi_steam                  {SDL_HINT_JOYSTICK_HIDAPI_STEAM};
inline constexpr auto joystick_hidapi_steam_home_led         {SDL_HINT_JOYSTICK_HIDAPI_STEAM_HOME_LED};
inline constexpr auto joystick_hidapi_steam_hori             {SDL_HINT_JOYSTICK_HIDAPI_STEAM_HORI};
inline constexpr auto joystick_hidapi_steamdeck              {SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK};
inline constexpr auto joystick_hidapi_switch                 {SDL_HINT_JOYSTICK_HIDAPI_SWITCH};
inline constexpr auto joystick_hidapi_switch2                {SDL_HINT_JOYSTICK_HIDAPI_SWITCH2};
inline constexpr auto joystick_hidapi_switch_home_led        {SDL_HINT_JOYSTICK_HIDAPI_SWITCH_HOME_LED};
inline constexpr auto joystick_hidapi_switch_player_led      {SDL_HINT_JOYSTICK_HIDAPI_SWITCH_PLAYER_LED};
inline constexpr auto joystick_hidapi_vertical_joy_cons      {SDL_HINT_JOYSTICK_HIDAPI_VERTICAL_JOY_CONS};
inline constexpr auto joystick_hidapi_wii                    {SDL_HINT_JOYSTICK_HIDAPI_WII};
inline constexpr auto joystick_hidapi_wii_player_led         {SDL_HINT_JOYSTICK_HIDAPI_WII_PLAYER_LED};
inline constexpr auto joystick_hidapi_xbox                   {SDL_HINT_JOYSTICK_HIDAPI_XBOX};
inline constexpr auto joystick_hidapi_xbox_360               {SDL_HINT_JOYSTICK_HIDAPI_XBOX_360};
inline constexpr auto joystick_hidapi_xbox_360_player_led    {SDL_HINT_JOYSTICK_HIDAPI_XBOX_360_PLAYER_LED};
inline constexpr auto joystick_hidapi_xbox_360_wireless      {SDL_HINT_JOYSTICK_HIDAPI_XBOX_360_WIRELESS};
inline constexpr auto joystick_hidapi_xbox_one               {SDL_HINT_JOYSTICK_HIDAPI_XBOX_ONE};
inline constexpr auto joystick_hidapi_xbox_one_home_led      {SDL_HINT_JOYSTICK_HIDAPI_XBOX_ONE_HOME_LED};
inline constexpr auto joystick_hidapi_zuiki                  {SDL_HINT_JOYSTICK_HIDAPI_ZUIKI};
inline constexpr auto joystick_iokit                         {SDL_HINT_JOYSTICK_IOKIT};
inline constexpr auto joystick_linux_classic                 {SDL_HINT_JOYSTICK_LINUX_CLASSIC};
inline constexpr auto joystick_linux_deadzones               {SDL_HINT_JOYSTICK_LINUX_DEADZONES};
inline constexpr auto joystick_linux_digital_hats            {SDL_HINT_JOYSTICK_LINUX_DIGITAL_HATS};
inline constexpr auto joystick_linux_hat_deadzones           {SDL_HINT_JOYSTICK_LINUX_HAT_DEADZONES};
inline constexpr auto joystick_mfi                           {SDL_HINT_JOYSTICK_MFI};
inline constexpr auto joystick_rawinput                      {SDL_HINT_JOYSTICK_RAWINPUT};
inline constexpr auto joystick_rawinput_correlate_xinput     {SDL_HINT_JOYSTICK_RAWINPUT_CORRELATE_XINPUT};
inline constexpr auto joystick_rog_chakram                   {SDL_HINT_JOYSTICK_ROG_CHAKRAM};
inline constexpr auto joystick_thread                        {SDL_HINT_JOYSTICK_THREAD};
inline constexpr auto joystick_throttle_devices              {SDL_HINT_JOYSTICK_THROTTLE_DEVICES};
inline constexpr auto joystick_throttle_devices_excluded     {SDL_HINT_JOYSTICK_THROTTLE_DEVICES_EXCLUDED};
inline constexpr auto joystick_wgi                           {SDL_HINT_JOYSTICK_WGI};
inline constexpr auto joystick_wheel_devices                 {SDL_HINT_JOYSTICK_WHEEL_DEVICES};
inline constexpr auto joystick_wheel_devices_excluded        {SDL_HINT_JOYSTICK_WHEEL_DEVICES_EXCLUDED};
inline constexpr auto joystick_zero_centered_devices         {SDL_HINT_JOYSTICK_ZERO_CENTERED_DEVICES};
inline constexpr auto keycode_options                        {SDL_HINT_KEYCODE_OPTIONS};
inline constexpr auto kmsdrm_atomic                          {SDL_HINT_KMSDRM_ATOMIC};
inline constexpr auto kmsdrm_device_index                    {SDL_HINT_KMSDRM_DEVICE_INDEX};
inline constexpr auto logging                                {SDL_HINT_LOGGING};
inline constexpr auto mac_background_app                     {SDL_HINT_MAC_BACKGROUND_APP};
inline constexpr auto mac_ctrl_click_emulate_right_click     {SDL_HINT_MAC_CTRL_CLICK_EMULATE_RIGHT_CLICK};
inline constexpr auto mac_opengl_async_dispatch              {SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH};
inline constexpr auto mac_option_as_alt                      {SDL_HINT_MAC_OPTION_AS_ALT};
inline constexpr auto mac_press_and_hold                     {SDL_HINT_MAC_PRESS_AND_HOLD};
inline constexpr auto mac_scroll_momentum                    {SDL_HINT_MAC_SCROLL_MOMENTUM};
inline constexpr auto main_callback_rate                     {SDL_HINT_MAIN_CALLBACK_RATE};
inline constexpr auto mouse_auto_capture                     {SDL_HINT_MOUSE_AUTO_CAPTURE};
inline constexpr auto mouse_default_system_cursor            {SDL_HINT_MOUSE_DEFAULT_SYSTEM_CURSOR};
inline constexpr auto mouse_double_click_radius              {SDL_HINT_MOUSE_DOUBLE_CLICK_RADIUS};
inline constexpr auto mouse_double_click_time                {SDL_HINT_MOUSE_DOUBLE_CLICK_TIME};
inline constexpr auto mouse_dpi_scale_cursors                {SDL_HINT_MOUSE_DPI_SCALE_CURSORS};
inline constexpr auto mouse_emulate_warp_with_relative       {SDL_HINT_MOUSE_EMULATE_WARP_WITH_RELATIVE};
inline constexpr auto mouse_focus_clickthrough               {SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH};
inline constexpr auto mouse_normal_speed_scale               {SDL_HINT_MOUSE_NORMAL_SPEED_SCALE};
inline constexpr auto mouse_relative_cursor_visible          {SDL_HINT_MOUSE_RELATIVE_CURSOR_VISIBLE};
inline constexpr auto mouse_relative_mode_center             {SDL_HINT_MOUSE_RELATIVE_MODE_CENTER};
inline constexpr auto mouse_relative_speed_scale             {SDL_HINT_MOUSE_RELATIVE_SPEED_SCALE};
inline constexpr auto mouse_relative_system_scale            {SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE};
inline constexpr auto mouse_relative_warp_motion             {SDL_HINT_MOUSE_RELATIVE_WARP_MOTION};
inline constexpr auto mouse_touch_events                     {SDL_HINT_MOUSE_TOUCH_EVENTS};
inline constexpr auto mute_console_keyboard                  {SDL_HINT_MUTE_CONSOLE_KEYBOARD};
inline constexpr auto no_signal_handlers                     {SDL_HINT_NO_SIGNAL_HANDLERS};
inline constexpr auto opengl_es_driver                       {SDL_HINT_OPENGL_ES_DRIVER};
inline constexpr auto opengl_force_srgb_framebuffer          {SDL_HINT_OPENGL_FORCE_SRGB_FRAMEBUFFER};
inline constexpr auto opengl_library                         {SDL_HINT_OPENGL_LIBRARY};
inline constexpr auto openvr_library                         {SDL_HINT_OPENVR_LIBRARY};
inline constexpr auto orientations                           {SDL_HINT_ORIENTATIONS};
inline constexpr auto pen_mouse_events                       {SDL_HINT_PEN_MOUSE_EVENTS};
inline constexpr auto pen_touch_events                       {SDL_HINT_PEN_TOUCH_EVENTS};
inline constexpr auto poll_sentinel                          {SDL_HINT_POLL_SENTINEL};
inline constexpr auto preferred_locales                      {SDL_HINT_PREFERRED_LOCALES};
inline constexpr auto ps2_gs_height                          {SDL_HINT_PS2_GS_HEIGHT};
inline constexpr auto ps2_gs_mode                            {SDL_HINT_PS2_GS_MODE};
inline constexpr auto ps2_gs_progressive                     {SDL_HINT_PS2_GS_PROGRESSIVE};
inline constexpr auto ps2_gs_width                           {SDL_HINT_PS2_GS_WIDTH};
inline constexpr auto quit_on_last_window_close              {SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE};
inline constexpr auto render_direct3d11_debug                {SDL_HINT_RENDER_DIRECT3D11_DEBUG};
inline constexpr auto render_direct3d11_warp                 {SDL_HINT_RENDER_DIRECT3D11_WARP};
inline constexpr auto render_direct3d_threadsafe             {SDL_HINT_RENDER_DIRECT3D_THREADSAFE};
inline constexpr auto render_driver                          {SDL_HINT_RENDER_DRIVER};
inline constexpr auto render_gpu_debug                       {SDL_HINT_RENDER_GPU_DEBUG};
inline constexpr auto render_gpu_low_power                   {SDL_HINT_RENDER_GPU_LOW_POWER};
inline constexpr auto render_line_method                     {SDL_HINT_RENDER_LINE_METHOD};
inline constexpr auto render_metal_prefer_low_power_device   {SDL_HINT_RENDER_METAL_PREFER_LOW_POWER_DEVICE};
inline constexpr auto render_vsync                           {SDL_HINT_RENDER_VSYNC};
inline constexpr auto render_vulkan_debug                    {SDL_HINT_RENDER_VULKAN_DEBUG};
inline constexpr auto return_key_hides_ime                   {SDL_HINT_RETURN_KEY_HIDES_IME};
inline constexpr auto rog_gamepad_mice                       {SDL_HINT_ROG_GAMEPAD_MICE};
inline constexpr auto rog_gamepad_mice_excluded              {SDL_HINT_ROG_GAMEPAD_MICE_EXCLUDED};
inline constexpr auto rpi_video_layer                        {SDL_HINT_RPI_VIDEO_LAYER};
inline constexpr auto screensaver_inhibit_activity_name      {SDL_HINT_SCREENSAVER_INHIBIT_ACTIVITY_NAME};
inline constexpr auto shutdown_dbus_on_quit                  {SDL_HINT_SHUTDOWN_DBUS_ON_QUIT};
inline constexpr auto storage_title_driver                   {SDL_HINT_STORAGE_TITLE_DRIVER};
inline constexpr auto storage_user_driver                    {SDL_HINT_STORAGE_USER_DRIVER};
inline constexpr auto thread_force_realtime_time_critical    {SDL_HINT_THREAD_FORCE_REALTIME_TIME_CRITICAL};
inline constexpr auto thread_priority_policy                 {SDL_HINT_THREAD_PRIORITY_POLICY};
inline constexpr auto timer_resolution                       {SDL_HINT_TIMER_RESOLUTION};
inline constexpr auto touch_mouse_events                     {SDL_HINT_TOUCH_MOUSE_EVENTS};
inline constexpr auto trackpad_is_touch_only                 {SDL_HINT_TRACKPAD_IS_TOUCH_ONLY};
inline constexpr auto tv_remote_as_joystick                  {SDL_HINT_TV_REMOTE_AS_JOYSTICK};
inline constexpr auto video_allow_screensaver                {SDL_HINT_VIDEO_ALLOW_SCREENSAVER};
inline constexpr auto video_display_priority                 {SDL_HINT_VIDEO_DISPLAY_PRIORITY};
inline constexpr auto video_double_buffer                    {SDL_HINT_VIDEO_DOUBLE_BUFFER};
inline constexpr auto video_driver                           {SDL_HINT_VIDEO_DRIVER};
inline constexpr auto video_dummy_save_frames                {SDL_HINT_VIDEO_DUMMY_SAVE_FRAMES};
inline constexpr auto video_egl_allow_getdisplay_fallback    {SDL_HINT_VIDEO_EGL_ALLOW_GETDISPLAY_FALLBACK};
inline constexpr auto video_force_egl                        {SDL_HINT_VIDEO_FORCE_EGL};
inline constexpr auto video_mac_fullscreen_menu_visibility   {SDL_HINT_VIDEO_MAC_FULLSCREEN_MENU_VISIBILITY};
inline constexpr auto video_mac_fullscreen_spaces            {SDL_HINT_VIDEO_MAC_FULLSCREEN_SPACES};
inline constexpr auto video_match_exclusive_mode_on_move     {SDL_HINT_VIDEO_MATCH_EXCLUSIVE_MODE_ON_MOVE};
inline constexpr auto video_metal_auto_resize_drawable       {SDL_HINT_VIDEO_METAL_AUTO_RESIZE_DRAWABLE};
inline constexpr auto video_minimize_on_focus_loss           {SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS};
inline constexpr auto video_offscreen_save_frames            {SDL_HINT_VIDEO_OFFSCREEN_SAVE_FRAMES};
inline constexpr auto video_sync_window_operations           {SDL_HINT_VIDEO_SYNC_WINDOW_OPERATIONS};
inline constexpr auto video_wayland_allow_libdecor           {SDL_HINT_VIDEO_WAYLAND_ALLOW_LIBDECOR};
inline constexpr auto video_wayland_mode_emulation           {SDL_HINT_VIDEO_WAYLAND_MODE_EMULATION};
inline constexpr auto video_wayland_mode_scaling             {SDL_HINT_VIDEO_WAYLAND_MODE_SCALING};
inline constexpr auto video_wayland_prefer_libdecor          {SDL_HINT_VIDEO_WAYLAND_PREFER_LIBDECOR};
inline constexpr auto video_wayland_scale_to_display         {SDL_HINT_VIDEO_WAYLAND_SCALE_TO_DISPLAY};
inline constexpr auto video_win_d3dcompiler                  {SDL_HINT_VIDEO_WIN_D3DCOMPILER};
inline constexpr auto video_x11_enable_xsync_ext             {SDL_HINT_VIDEO_X11_ENABLE_XSYNC_EXT};
inline constexpr auto video_x11_external_window_input        {SDL_HINT_VIDEO_X11_EXTERNAL_WINDOW_INPUT};
inline constexpr auto video_x11_net_wm_bypass_compositor     {SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR};
inline constexpr auto video_x11_net_wm_ping                  {SDL_HINT_VIDEO_X11_NET_WM_PING};
inline constexpr auto video_x11_nodirectcolor                {SDL_HINT_VIDEO_X11_NODIRECTCOLOR};
inline constexpr auto video_x11_scaling_factor               {SDL_HINT_VIDEO_X11_SCALING_FACTOR};
inline constexpr auto video_x11_visualid                     {SDL_HINT_VIDEO_X11_VISUALID};
inline constexpr auto video_x11_window_visualid              {SDL_HINT_VIDEO_X11_WINDOW_VISUALID};
inline constexpr auto video_x11_xrandr                       {SDL_HINT_VIDEO_X11_XRANDR};
inline constexpr auto vita_enable_back_touch                 {SDL_HINT_VITA_ENABLE_BACK_TOUCH};
inline constexpr auto vita_enable_front_touch                {SDL_HINT_VITA_ENABLE_FRONT_TOUCH};
inline constexpr auto vita_module_path                       {SDL_HINT_VITA_MODULE_PATH};
inline constexpr auto vita_pvr_init                          {SDL_HINT_VITA_PVR_INIT};
inline constexpr auto vita_pvr_opengl                        {SDL_HINT_VITA_PVR_OPENGL};
inline constexpr auto vita_resolution                        {SDL_HINT_VITA_RESOLUTION};
inline constexpr auto vita_touch_mouse_device                {SDL_HINT_VITA_TOUCH_MOUSE_DEVICE};
inline constexpr auto vulkan_display                         {SDL_HINT_VULKAN_DISPLAY};
inline constexpr auto vulkan_library                         {SDL_HINT_VULKAN_LIBRARY};
inline constexpr auto wave_chunk_limit                       {SDL_HINT_WAVE_CHUNK_LIMIT};
inline constexpr auto wave_riff_chunk_size                   {SDL_HINT_WAVE_RIFF_CHUNK_SIZE};
inline constexpr auto wave_truncation                        {SDL_HINT_WAVE_TRUNCATION};
inline constexpr auto window_activate_when_raised            {SDL_HINT_WINDOW_ACTIVATE_WHEN_RAISED};
inline constexpr auto window_activate_when_shown             {SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN};
inline constexpr auto window_allow_topmost                   {SDL_HINT_WINDOW_ALLOW_TOPMOST};
inline constexpr auto window_frame_usable_while_cursor_hidden{SDL_HINT_WINDOW_FRAME_USABLE_WHILE_CURSOR_HIDDEN};
inline constexpr auto windows_close_on_alt_f4                {SDL_HINT_WINDOWS_CLOSE_ON_ALT_F4};
inline constexpr auto windows_enable_menu_mnemonics          {SDL_HINT_WINDOWS_ENABLE_MENU_MNEMONICS};
inline constexpr auto windows_enable_messageloop             {SDL_HINT_WINDOWS_ENABLE_MESSAGELOOP};
inline constexpr auto windows_erase_background_mode          {SDL_HINT_WINDOWS_ERASE_BACKGROUND_MODE};
inline constexpr auto windows_force_semaphore_kernel         {SDL_HINT_WINDOWS_FORCE_SEMAPHORE_KERNEL};
inline constexpr auto windows_gameinput                      {SDL_HINT_WINDOWS_GAMEINPUT};
inline constexpr auto windows_intresource_icon               {SDL_HINT_WINDOWS_INTRESOURCE_ICON};
inline constexpr auto windows_intresource_icon_small         {SDL_HINT_WINDOWS_INTRESOURCE_ICON_SMALL};
inline constexpr auto windows_raw_keyboard                   {SDL_HINT_WINDOWS_RAW_KEYBOARD};
inline constexpr auto windows_raw_keyboard_exclude_hotkeys   {SDL_HINT_WINDOWS_RAW_KEYBOARD_EXCLUDE_HOTKEYS};
inline constexpr auto windows_raw_keyboard_inputsink         {SDL_HINT_WINDOWS_RAW_KEYBOARD_INPUTSINK};
inline constexpr auto windows_use_d3d9ex                     {SDL_HINT_WINDOWS_USE_D3D9EX};
inline constexpr auto x11_force_override_redirect            {SDL_HINT_X11_FORCE_OVERRIDE_REDIRECT};
inline constexpr auto x11_window_type                        {SDL_HINT_X11_WINDOW_TYPE};
inline constexpr auto x11_xcb_library                        {SDL_HINT_X11_XCB_LIBRARY};
inline constexpr auto xinput_enabled                         {SDL_HINT_XINPUT_ENABLED};

} // namespace hint
} // namespace sdl

#endif // SDLPP_HINTS_HPP
