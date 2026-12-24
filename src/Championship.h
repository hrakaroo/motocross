#pragma once
#import <Foundation/Foundation.h>
#include "Race.h"
namespace red {
inline NSString* courseName(int i) {
    return (@[ @"TIMBERLINE RIDGE", @"BLACKWATER FALLS", @"GLACIER PASS", @"CEDAR INLET" ])[i];
}
inline NSString* levelName(int i) { return (@[ @"ROOKIE", @"SPORT", @"PRO" ])[i]; }
inline NSString* kitName(int i) { return (@[ @"REDLINE", @"POLAR", @"CROWN" ])[i]; }
inline NSString* graphicsName(int i) { return (@[ @"AUTO", @"900P", @"1080P" ])[i]; }
using Order = std::array<int, rivalCount + 1>;
inline Order flagOrder(const Bike& b, const Field& field) {
    Order order{0, 1, 2, 3, 4};
    auto rider = [&](int i) -> const Bike& { return i ? field.riders[i - 1].b : b; };
    std::stable_sort(order.begin(), order.end(), [&](int i, int j) {
        const auto& a = rider(i);
        const auto& other = rider(j);
        if (a.done != other.done)
            return a.done;
        return a.done ? a.time < other.time : raceStation(a) > raceStation(other);
    });
    return order;
}
// One save slot. Persist the finishing orders instead of mutable totals
// so a resumed series cannot award the same round twice.
struct Cup {
    int rounds = 0, level = 1, stages = courseCount;
    std::array<Order, courseCount> results{};
    static constexpr Order scores{10, 7, 5, 3, 1};
    int points(int id) const {
        int total = 0;
        for (int i = 0; i < rounds; i++)
            for (int j = 0; j <= rivalCount; j++)
                if (results[i][j] == id)
                    total += scores[j];
        return total;
    }
    bool complete() const { return rounds == stages; }
    Order standings() const {
        // Count back to the most recent finish on equal points.
        Order order = rounds ? results[rounds - 1] : Order{0, 1, 2, 3, 4};
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return points(a) > points(b); });
        return order;
    }
    NSArray* save() const {
        NSMutableArray* data = [NSMutableArray arrayWithObjects:@(level), @(stages), nil];
        for (int i = 0; i < rounds; i++)
            for (int j : results[i])
                [data addObject:@(j)];
        return data;
    }
    void restore(NSArray* data, bool legacy = false) {
        // Keep a three-stage Cup in progress (or already won) on its original schedule.
        int header = legacy ? 1 : 2;
        if (data.count < header || data.count > header + courseCount * 5 || (data.count - header) % 5)
            return;
        for (id number in data)
            if (![number isKindOfClass:NSNumber.class] || [number doubleValue] != [number intValue])
                return;
        Cup copy;
        copy.level = [data[0] intValue];
        if (copy.level < 0 || copy.level > 2)
            return;
        copy.rounds = int(data.count - header) / 5;
        copy.stages = legacy ? (copy.rounds ? 3 : courseCount) : [data[1] intValue];
        if (copy.stages < 3 || copy.stages > courseCount || copy.rounds > copy.stages)
            return;
        for (int i = 0; i < copy.rounds; i++) {
            int mask = 0;
            for (int j = 0; j <= rivalCount; j++) {
                int rider = [data[header + i * 5 + j] intValue];
                if (rider < 0 || rider > rivalCount || (mask & (1 << rider)))
                    return;
                mask |= 1 << rider;
                copy.results[i][j] = rider;
            }
        }
        *this = copy;
    }
};
struct Event {
    Cup cup;
    bool series = false;
    int skill = 1, unlocked = 0, kit = 0, quality = 0, reward = 0;
    int level() const { return series ? cup.level : skill; }
    float steeringHelp() const { return level() == 0 ? 1.f : level() == 1 ? .45f : 0.f; }
    bool award(const Order& order) {
        if (!series || cup.complete() || cup.rounds != courseIndex())
            return false;
        cup.results[cup.rounds++] = order;
        int earned = cup.complete() && cup.standings()[0] == 0 ? 2 : 1;
        reward = earned > unlocked ? earned : 0;
        unlocked = std::max(unlocked, earned);
        return true;
    }
    void read(NSUserDefaults* d) {
        NSArray* data = [d arrayForKey:@"bc-cup-2"];
        cup.restore(data ?: [d arrayForKey:@"bc-cup-1"], !data);
        skill = [d objectForKey:@"skill"] ? std::clamp<int>([d integerForKey:@"skill"], 0, 2) : 1;
        quality = [d objectForKey:@"quality"] ? std::clamp<int>([d integerForKey:@"quality"], 0, 2)
                                              : int([d boolForKey:@"low"]);
        unlocked = std::clamp<int>([d integerForKey:@"kits"], 0, 2);
        kit = std::clamp<int>([d integerForKey:@"kit"], 0, unlocked);
    }
    void save(NSUserDefaults* d) const {
        [d setObject:cup.save() forKey:@"bc-cup-2"];
        [d setInteger:skill forKey:@"skill"];
        [d setInteger:quality forKey:@"quality"];
        [d setInteger:unlocked forKey:@"kits"];
        [d setInteger:kit forKey:@"kit"];
    }
};
} // namespace red
