#pragma once

#include "utils.hh"

template <typename Lhs, typename Rhs>
bool bimap<Lhs, Rhs>::insert(const Lhs &vl, const Rhs &vr) {
  if (lhs_.contains(vl) || !rhs_.insert({vr, vl}).second)
    return false;
  lhs_.insert({vl, vr});
  return true;
}

template <typename Lhs, typename Rhs>
bool bimap<Lhs, Rhs>::insert(const Rhs &vr, const Lhs &vl) {
  return insert(vl, vr);
}

template <typename Lhs, typename Rhs>
std::size_t bimap<Lhs, Rhs>::erase(const Lhs &vl) {
  const auto it = lhs_.find(vl);
  if (it == lhs_.end())
    return 0;
  rhs_.erase(it->second);
  lhs_.erase(it);
  return 1;
}

template <typename Lhs, typename Rhs>
std::size_t bimap<Lhs, Rhs>::erase(const Rhs &vr) {
  const auto it = rhs_.find(vr);
  if (it == rhs_.end())
    return 0;
  lhs_.erase(it->second);
  rhs_.erase(it);
  return 1;
}

template <typename Lhs, typename Rhs>
auto bimap<Lhs, Rhs>::find(const Lhs &vl) const -> iteratorLhs {
  return lhs_.find(vl);
}

template <typename Lhs, typename Rhs>
auto bimap<Lhs, Rhs>::find(const Rhs &vr) const -> iteratorRhs {
  return rhs_.find(vr);
}

template <typename Lhs, typename Rhs>
std::size_t bimap<Lhs, Rhs>::size() const {
  return lhs_.size();
}

template <typename Lhs, typename Rhs> void bimap<Lhs, Rhs>::clear() {
  lhs_.clear();
  rhs_.clear();
}

template <typename Lhs, typename Rhs>
auto bimap<Lhs, Rhs>::get_lhs() const -> const mapLhs & {
  return lhs_;
}

template <typename Lhs, typename Rhs>
auto bimap<Lhs, Rhs>::get_rhs() const -> const mapRhs & {
  return rhs_;
}
