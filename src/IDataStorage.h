#ifndef IDATASTORAGE_H
#define IDATASTORAGE_H

// Interface for saving and loading the whole system state.
// The rest of the program only knows this interface, so JSON could later be
// replaced by CSV or SQLite without changing the managers, controllers or views.
class IDataStorage {
public:
    virtual ~IDataStorage() = default;

    virtual bool save() = 0;
    virtual bool load() = 0;
};

#endif
