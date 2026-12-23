#ifndef SDLPP_BLENDMODE_HPP
#define SDLPP_BLENDMODE_HPP

#include <SDL3/SDL_blendmode.h>
#include <functional>
#include <stdexcept>
#include <type_traits>

namespace sdl
{
class blend_mode
{
public:
  enum class value
    : SDL_BlendMode
  {
    none                = SDL_BLENDMODE_NONE,
    blend               = SDL_BLENDMODE_BLEND,
    blend_premultiplied = SDL_BLENDMODE_BLEND_PREMULTIPLIED,
    add                 = SDL_BLENDMODE_ADD,
    add_premultiplied   = SDL_BLENDMODE_ADD_PREMULTIPLIED,
    mod                 = SDL_BLENDMODE_MOD,
    mul                 = SDL_BLENDMODE_MUL
  };

  enum class factor
    : std::underlying_type_t<SDL_BlendFactor>
  {
    zero                = SDL_BLENDFACTOR_ZERO,
    one                 = SDL_BLENDFACTOR_ONE,
    src_color           = SDL_BLENDFACTOR_SRC_COLOR,
    one_minus_src_color = SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR,
    src_alpha           = SDL_BLENDFACTOR_SRC_ALPHA,
    one_minus_src_alpha = SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
    dst_color           = SDL_BLENDFACTOR_DST_COLOR,
    one_minus_dst_color = SDL_BLENDFACTOR_ONE_MINUS_DST_COLOR,
    dst_alpha           = SDL_BLENDFACTOR_DST_ALPHA,
    one_minus_dst_alpha = SDL_BLENDFACTOR_ONE_MINUS_DST_ALPHA
  };

  enum class operation
    : std::underlying_type_t<SDL_BlendOperation>
  {
    add              = SDL_BLENDOPERATION_ADD,
    subtract         = SDL_BLENDOPERATION_SUBTRACT,
    reverse_subtract = SDL_BLENDOPERATION_REV_SUBTRACT,
    minimum          = SDL_BLENDOPERATION_MINIMUM,
    maximum          = SDL_BLENDOPERATION_MAXIMUM
  };


  static blend_mode const none;
  static blend_mode const blend;
  static blend_mode const blend_premultiplied;
  static blend_mode const add;
  static blend_mode const add_premultiplied;
  static blend_mode const mod;
  static blend_mode const mul;

private:
  SDL_BlendMode m_val;

private:
  static constexpr
  factor
  s_verify(
      factor val)
  {
    if (val < factor::zero || factor::one_minus_dst_alpha < val)
      throw std::invalid_argument{"invalid factor"};

    return val;
  }

  static constexpr
  operation
  s_verify(
      operation val)
  {
    if (val < operation::add || operation::maximum < val)
      throw std::invalid_argument{"invalid operation"};

    return val;
  }

  static constexpr
  SDL_BlendMode
  s_verify(
      SDL_BlendMode val)
  {
    switch (val)
    {
    case SDL_BLENDMODE_NONE:
    case SDL_BLENDMODE_BLEND:
    case SDL_BLENDMODE_BLEND_PREMULTIPLIED:
    case SDL_BLENDMODE_ADD:
    case SDL_BLENDMODE_ADD_PREMULTIPLIED:
    case SDL_BLENDMODE_MOD:
    case SDL_BLENDMODE_MUL:                 return val;
    default:                                break;
    }

    if ((val & 0xF000F000) != 0)
      throw std::invalid_argument{"invalid blend mode"};

    s_verify(static_cast<factor   >((val >>  4) & 0xFu));
    s_verify(static_cast<factor   >((val >>  8) & 0xFu));
    s_verify(static_cast<operation>((val >>  0) & 0xFu));
    s_verify(static_cast<factor   >((val >> 20) & 0xFu));
    s_verify(static_cast<factor   >((val >> 24) & 0xFu));
    s_verify(static_cast<operation>((val >> 16) & 0xFu));

    return val;
  }

public:
  constexpr
  blend_mode(
      value val)
    : m_val{s_verify(static_cast<SDL_BlendMode>(val))}
  { }

  blend_mode(
      factor src_color, factor dst_color, operation op_color,
      factor src_alpha, factor dst_alpha, operation op_alpha)
    : m_val{SDL_ComposeCustomBlendMode(
          static_cast<SDL_BlendFactor   >(s_verify(src_color)),
          static_cast<SDL_BlendFactor   >(s_verify(dst_color)),
          static_cast<SDL_BlendOperation>(s_verify(op_color )),
          static_cast<SDL_BlendFactor   >(s_verify(src_alpha)),
          static_cast<SDL_BlendFactor   >(s_verify(dst_alpha)),
          static_cast<SDL_BlendOperation>(s_verify(op_alpha )))}
  { }


  [[nodiscard]] constexpr
  bool
  operator==(
      blend_mode const &) const
  = default;

  [[nodiscard]] constexpr
  bool
  operator==(
      value val) const
  noexcept
  { return this->get_value() == val; }


  [[nodiscard]] constexpr
  value
  get_value() const
  noexcept
  { return static_cast<value>(this->m_val); }

  constexpr
  operator value() const
  noexcept
  { return this->get_value(); }

  explicit constexpr
  operator SDL_BlendMode() const
  noexcept
  { return this->m_val; }
};

inline constexpr blend_mode blend_mode::none               {value::none};
inline constexpr blend_mode blend_mode::blend              {value::blend};
inline constexpr blend_mode blend_mode::blend_premultiplied{value::blend_premultiplied};
inline constexpr blend_mode blend_mode::add                {value::add};
inline constexpr blend_mode blend_mode::add_premultiplied  {value::add_premultiplied};
inline constexpr blend_mode blend_mode::mod                {value::mod};
inline constexpr blend_mode blend_mode::mul                {value::mul};

} // namespace sdl


template<>
struct std::hash<sdl::blend_mode>
{
public:
  [[nodiscard]]
  size_t
  operator()(
      sdl::blend_mode val) const
  noexcept
  { return hash<sdl::blend_mode::value>{}(val); }
};

#endif // SDLPP_BLENDMODE_HPP
