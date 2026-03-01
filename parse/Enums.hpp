#pragma once

struct Method {
    enum type {
        NONE_,
        GET_,
        POST_,
        DELETE_
    };
};

struct State {
    enum step {
        REQLINE,
        HEADERS,
        BODY,
        DONE,
        FAILED
    };
};
