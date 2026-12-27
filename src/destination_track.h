// edworld — whose answer counts for the jump's destination: the data source's (EHT, edworld_eht) before EDSM's, and
// EDSM's only for the choice of a destination it was asked for. The rules alone, no data and no locks: game_state.cc
// keeps the track under the list's lock and stores what these rules let through under the same hold.
// Plain C++ (no Windows types), so the test builds it as is.
#pragma once

#include <cstdint>

namespace edworld
  {
  ///\brief what EDSM is asked: the system, and which choice of a destination asks. The same system chosen again is
  /// another choice
  struct edsm_question_t
    {
    std::uint64_t system;
    std::uint32_t choice;
    };

  ///\brief what of EDSM's answer counts
  struct edsm_use_t
    {
    bool allegiance;
    bool list;

    auto operator==(edsm_use_t const &) const -> bool = default;
    };

  struct destination_track_t
    {
    ///\brief the destination, 0 when none
    std::uint64_t system;
    ///\brief grows with each change of the destination
    std::uint32_t choice;
    ///\brief EDSM was asked for this choice, or need not be
    bool asked;
    ///\brief the data source said something of this choice: it knows the system, it lists its factions
    bool answered;
    bool known;
    bool listed;

    auto operator==(destination_track_t const &) const -> bool = default;

    ///\brief the destination Status.json names; true when it is another one, and nothing is known of it yet
    [[nodiscard]]
    constexpr auto choose(std::uint64_t destination) noexcept -> bool
      {
      if(destination == system)
        return false;
      *this = destination_track_t{
        .system = destination, .choice = choice + 1u, .asked = false, .answered = false, .known = false, .listed = false
      };
      return true;
      }

    ///\brief the data source's first word on the destination; what it lists EDSM is not asked for
    constexpr auto source_says(bool knows_system, bool lists_factions) noexcept -> void
      {
      answered = true;
      known = knows_system;
      listed = knows_system and lists_factions;
      asked = asked or listed;
      }

    ///\brief EDSM is to be asked: there is no data source, it let its time pass without a word, or it has no list
    [[nodiscard]]
    constexpr auto wants_edsm(bool have_source, bool source_time_over) const noexcept -> bool
      {
      return system != 0u and not asked and (not have_source or (answered ? not listed : source_time_over));
      }

    [[nodiscard]]
    constexpr auto ask() noexcept -> edsm_question_t
      {
      asked = true;
      return edsm_question_t{.system = system, .choice = choice};
      }

    ///\brief what of the answer to the question counts now: nothing once the destination has changed since, and nothing
    /// the data source has said itself meanwhile
    [[nodiscard]]
    constexpr auto use_of(edsm_question_t const & question) const noexcept -> edsm_use_t
      {
      bool const current{question.choice == choice and question.system == system};
      return edsm_use_t{.allegiance = current and not known, .list = current and not listed};
      }
    };
  }  // namespace edworld
