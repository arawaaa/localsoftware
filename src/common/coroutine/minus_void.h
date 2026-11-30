#pragma once

#include <tuple>
#include <variant>
#include <memory>

using namespace std;
struct sentinel {};

struct util {
    template <int app, int ...Ints>
    static integer_sequence<int, app, Ints...> merge(integer_sequence<int, Ints...>) {
        return integer_sequence<int, app, Ints...>{};
    }

    template <typename Add, typename... Others>
    static variant<Add, Others...> merge_variant(variant<Others...> other) {
        return {get<0>(other)};
    }

    template <typename Add>
    static variant<sentinel> merge_variant(sentinel) {
        return {};
    }
};

template <int idx, typename T>
struct idxd {
    T item;
};

template <int idx>
struct idxd<idx, void> {
};

template <int idx, typename ...Args>
struct minus_void {
};

template <int idx, typename First, typename ...Ts>
struct minus_void<idx, First, Ts...> {
    typedef decltype(tuple_cat(declval<tuple<First>>(), declval<typename minus_void<idx + 1, Ts...>::type>())) type;
    typedef decltype(util::merge<idx>(declval<typename minus_void<idx + 1, Ts...>::seq>())) seq;
    typedef conditional_t<is_same_v<typename minus_void<idx + 1, Ts...>::var, sentinel>, variant<idxd<idx, First>, sentinel>, decltype(util::merge_variant<idxd<idx, First>>(declval<typename minus_void<idx + 1, Ts...>::var>()))> var;
};

template <int idx, typename ...Ts>
struct minus_void<idx, void, Ts...> {
    typedef typename minus_void<idx + 1, Ts...>::type type;
    typedef typename minus_void<idx + 1, Ts...>::seq seq;
    typedef conditional_t<is_same_v<typename minus_void<idx + 1, Ts...>::var, sentinel>, variant<idxd<idx, void>, sentinel>, decltype(util::merge_variant<idxd<idx, void>>(declval<typename minus_void<idx + 1, Ts...>::var>()))> var;
};

template <int idx>
struct minus_void<idx> {
    typedef tuple<> type;
    typedef integer_sequence<int> seq;
    typedef sentinel var;
};

// minus_void<0, void>::var a;
