
#pragma once

#include <string>

#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
#include "service/RepositoryContext.h"

using namespace std;

class LcaFinder {
private:
    struct AncestorDistance {
        string id;
        int distance;

        AncestorDistance() : distance(0) {}

        AncestorDistance(const string& commitId, int d)
            : id(commitId), distance(d) {}
    };

public:
    static const Commit* find(
        const RepositoryContext& context,
        const string& firstId,
        const string& secondId) {

        if (firstId.empty() || secondId.empty()) {
            return nullptr;
        }

        MyArrayList<AncestorDistance> firstAncestors;
        MyArrayList<AncestorDistance> queue;
        queue.add(AncestorDistance(firstId, 0));

        for (int cursor = 0; cursor < queue.size(); cursor++) {
            const AncestorDistance current = queue.get(cursor);

            if (findDistance(firstAncestors, current.id) >= 0) {
                continue;
            }

            const Commit* commit = context.findCommit(current.id);

            if (commit == nullptr) {
                throw StorageException(
                    "Commit is missing: " + current.id);
            }

            firstAncestors.add(current);

            if (!commit->parentHash().empty()) {
                queue.add(AncestorDistance(
                    commit->parentHash(), current.distance + 1));
            }

            if (!commit->secondParentHash().empty()) {
                queue.add(AncestorDistance(
                    commit->secondParentHash(), current.distance + 1));
            }
        }

        MyArrayList<AncestorDistance> secondVisited;
        MyArrayList<AncestorDistance> secondQueue;
        secondQueue.add(AncestorDistance(secondId, 0));

        const Commit* best = nullptr;
        int bestMaxDistance = 0;
        int bestTotalDistance = 0;

        while (!secondQueue.isEmpty()) {
            const AncestorDistance current = secondQueue.get(0);
            secondQueue.removeAt(0);

            if (findDistance(secondVisited, current.id) >= 0) {
                continue;
            }

            const Commit* commit = context.findCommit(current.id);

            if (commit == nullptr) {
                throw StorageException(
                    "Commit is missing: " + current.id);
            }

            secondVisited.add(current);

            const int firstDistance =
                findDistance(firstAncestors, current.id);

            if (firstDistance >= 0) {
                const int maxDistance =
                    firstDistance > current.distance
                        ? firstDistance
                        : current.distance;

                const int totalDistance =
                    firstDistance + current.distance;

                if (best == nullptr ||
                    maxDistance < bestMaxDistance ||
                    (maxDistance == bestMaxDistance &&
                     totalDistance < bestTotalDistance)) {
                    best = commit;
                    bestMaxDistance = maxDistance;
                    bestTotalDistance = totalDistance;
                }
            }

            if (!commit->parentHash().empty()) {
                secondQueue.add(AncestorDistance(
                    commit->parentHash(), current.distance + 1));
            }

            if (!commit->secondParentHash().empty()) {
                secondQueue.add(AncestorDistance(
                    commit->secondParentHash(), current.distance + 1));
            }
        }

        return best;
    }

private:
    static int findDistance(
        const MyArrayList<AncestorDistance>& ancestors,
        const string& id) {

        for (int i = 0; i < ancestors.size(); i++) {
            if (ancestors.get(i).id == id) {
                return ancestors.get(i).distance;
            }
        }

        return -1;
    }
};
