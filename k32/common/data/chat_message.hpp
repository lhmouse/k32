// This file is part of k32.
// Copyright (C) 2024-2026 LH_Mouse. All wrongs reserved.

#ifndef K32_COMMON_DATA_CHAT_MESSAGE_
#define K32_COMMON_DATA_CHAT_MESSAGE_

#include "../../fwd.hpp"
namespace k32 {

struct Chat_Message
  {
    system_time timestamp;
    cow_string raw_payload;

#ifdef K32_FRIENDS_A40BD99F_5E7D_486F_A905_656CBDBE52AB_
    Chat_Message() noexcept = default;
#endif
    Chat_Message(const Chat_Message&) = default;
    Chat_Message(Chat_Message&&) = default;
    Chat_Message& operator=(const Chat_Message&) & = default;
    Chat_Message& operator=(Chat_Message&&) & = default;
    ~Chat_Message();

    static const Chat_Message null;

    explicit operator
    bool() const noexcept
      {
         return this->timestamp != system_time();
      }

    struct timestamp_less
      {
        bool
        operator()(const Chat_Message& lhs, const Chat_Message& rhs) const noexcept
          {
            return lhs.timestamp < rhs.timestamp;
          }

        bool
        operator()(system_time timestamp, const Chat_Message& rhs) const noexcept
          {
            return timestamp < rhs.timestamp;
          }

        bool
        operator()(const Chat_Message& lhs, system_time timestamp) const noexcept
          {
            return lhs.timestamp < timestamp;
          }
      };

    struct timestamp_greater
      {
        bool
        operator()(const Chat_Message& lhs, const Chat_Message& rhs) const noexcept
          {
            return lhs.timestamp > rhs.timestamp;
          }

        bool
        operator()(system_time timestamp, const Chat_Message& rhs) const noexcept
          {
            return timestamp > rhs.timestamp;
          }

        bool
        operator()(const Chat_Message& lhs, system_time timestamp) const noexcept
          {
            return lhs.timestamp > timestamp;
          }
      };

    void
    parse_from_string(const cow_string& str);

    cow_string
    serialize_to_string() const;
  };

}  // namespace k32
#endif
