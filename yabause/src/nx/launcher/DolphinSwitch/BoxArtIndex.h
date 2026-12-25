// SPDX-License-Identifier: GPL-2.0-or-later
//
// Picks a game's box art from the names in the libretro Saturn thumbnail collection
// (romfs:/boxart/saturn.txt). The index's first line is the collection's commit; every other line
// is a picture's name without ".png", followed by a tab and the real file's name for an alias.

#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace DolphinSwitch::BoxArt
{
struct Match
{
  std::string name;  // as listed
  std::string file;  // file to download, without ".png"
  int score = 0;
};

// A disc image's file name without its "(USA) (Disc 1)" style tags
inline std::string StripTags(const std::string& title)
{
  std::string output;
  int depth = 0;
  for (char value : title)
  {
    if (value == '(' || value == '[')
    {
      ++depth;
      continue;
    }
    if ((value == ')' || value == ']') && depth > 0)
    {
      --depth;
      value = ' ';
    }
    if (depth > 0)
      continue;
    if (value == '_')
      value = ' ';
    // " - " between a title and its subtitle
    if (value == '-' && !output.empty() && output.back() == ' ')
      continue;
    if (value == ' ' && (output.empty() || output.back() == ' '))
      continue;
    output += value;
  }
  while (!output.empty() && output.back() == ' ')
    output.pop_back();
  // "Legend of Oasis, The" -> "The Legend of Oasis"
  if (output.ends_with(", The"))
    output = "The " + output.substr(0, output.size() - 5);
  // Nothing useful outside the brackets: use the name as it is
  return output.size() < 3 ? title : output;
}

inline std::string LowerText(std::string_view text)
{
  std::string output(text);
  for (char& value : output)
    value = static_cast<char>(std::tolower(static_cast<unsigned char>(value)));
  return output;
}

// Lower-case words, with Roman numerals as digits so "Dragon Force 2" finds "Dragon Force II"
inline std::vector<std::string> Words(const std::string& title)
{
  std::vector<std::string> words;
  std::string word;
  const auto flush = [&] {
    if (word == "ii") word = "2";
    else if (word == "iii") word = "3";
    else if (word == "iv") word = "4";
    if (!word.empty())
      words.push_back(word);
    word.clear();
  };
  for (const char value : LowerText(StripTags(title)))
  {
    if (std::isalnum(static_cast<unsigned char>(value)))
      word += value;
    else if (value != '\'')
      flush();
  }
  flush();
  return words;
}

inline std::string Join(const std::vector<std::string>& words)
{
  std::string output;
  for (const std::string& word : words)
    output += word;
  return output;
}

inline bool IsNumber(const std::string& word)
{
  return !word.empty() &&
         std::all_of(word.begin(), word.end(), [](unsigned char c) { return std::isdigit(c); });
}

// How many of 'words' spell exactly 'text' when joined, or 0
inline std::size_t PrefixWords(const std::vector<std::string>& words, const std::string& text)
{
  std::string joined;
  for (std::size_t index = 0; index < words.size() && joined.size() < text.size(); ++index)
  {
    joined += words[index];
    if (joined == text)
      return index + 1;
  }
  return 0;
}

// 0 when the names don't belong to the same game
inline int NameScore(const std::vector<std::string>& wanted, const std::vector<std::string>& actual)
{
  const std::string wanted_text = Join(wanted);
  const std::string actual_text = Join(actual);
  if (wanted_text.empty() || actual_text.empty())
    return 0;
  if (wanted_text == actual_text)
    return 1000;
  const int difference = std::min<int>(
      200, std::abs(static_cast<int>(wanted_text.size()) - static_cast<int>(actual_text.size())));
  // "Albert Odyssey" -> "Albert Odyssey - Legend of Eldean", but not "Game" -> "Game 2"
  if (wanted_text.size() >= 5)
  {
    if (const std::size_t used = PrefixWords(actual, wanted_text);
        used > 0 && !IsNumber(actual[used]))
      return 700 - difference;
  }
  // "Panzer Dragoon Zwei" -> "Panzer Dragoon II Zwei"
  if (wanted.size() >= 2 && std::all_of(wanted.begin(), wanted.end(), [&](const std::string& word) {
        return std::find(actual.begin(), actual.end(), word) != actual.end();
      }))
    return 450 - difference;
  // "Guardian Heroes Undub" -> "Guardian Heroes"
  if (actual.size() >= 2)
  {
    if (const std::size_t used = PrefixWords(wanted, actual_text);
        used > 0 && std::none_of(wanted.begin() + used, wanted.end(), IsNumber))
      return 400 - difference;
  }
  return 0;
}

// The "Disc N" in a name, or 0
inline int DiscNumber(const std::string& lower)
{
  const std::size_t position = lower.find("disc ");
  return position != std::string::npos && position + 5 < lower.size() &&
                 std::isdigit(static_cast<unsigned char>(lower[position + 5])) ?
             lower[position + 5] - '0' :
             0;
}

// Matches for a disc image's name, best first, at most one per picture. 'region' ("japan", "usa",
// "europe" or empty) is the disc's own and is only used when the name doesn't say.
inline std::vector<Match> Find(std::string_view index, const std::string& title,
                               const std::string& region, std::size_t limit)
{
  const std::vector<std::string> wanted = Words(title);
  const std::string wanted_lower = LowerText(title);
  std::string wanted_region = region;
  for (const char* name : {"japan", "usa", "europe"})
  {
    if (wanted_lower.find(std::string("(") + name) != std::string::npos)
      wanted_region = name;
  }
  const int wanted_disc = DiscNumber(wanted_lower);

  std::vector<Match> matches;
  std::size_t start = index.find('\n');
  while (start != std::string_view::npos && ++start < index.size())
  {
    const std::size_t end = index.find('\n', start);
    std::string_view line =
        index.substr(start, end == std::string_view::npos ? end : end - start);
    start = end;
    if (!line.empty() && line.back() == '\r')
      line.remove_suffix(1);
    if (line.empty())
      continue;
    const std::size_t tab = line.find('\t');
    Match match;
    match.name = std::string(line.substr(0, tab));
    match.file = tab == std::string_view::npos ? match.name : std::string(line.substr(tab + 1));
    match.score = NameScore(wanted, Words(match.name));
    if (match.score == 0)
      continue;
    const std::string lower = LowerText(match.name);
    if (lower == wanted_lower)
      match.score += 500;
    if (!wanted_region.empty() && lower.find(wanted_region) != std::string::npos)
      match.score += 60;
    if (const int disc = DiscNumber(lower); wanted_disc != 0 && disc != 0)
      match.score += disc == wanted_disc ? 20 : -10;
    for (const char* sample : {"demo", "sample", "taikenban", "trial"})
    {
      if (lower.find(sample) != std::string::npos && wanted_lower.find(sample) == std::string::npos)
        match.score -= 80;
    }
    matches.push_back(std::move(match));
  }
  std::sort(matches.begin(), matches.end(), [](const Match& left, const Match& right) {
    if (left.score != right.score)
      return left.score > right.score;
    if (left.name.size() != right.name.size())
      return left.name.size() < right.name.size();
    return left.name < right.name;
  });
  std::unordered_set<std::string> seen;
  std::vector<Match> output;
  for (Match& match : matches)
  {
    if (output.size() >= limit)
      break;
    if (seen.insert(match.file).second)
      output.push_back(std::move(match));
  }
  return output;
}
}  // namespace DolphinSwitch::BoxArt
