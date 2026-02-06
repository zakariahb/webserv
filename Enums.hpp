#pragma once

struct Method {
    enum type {
        NONE_,
        GET_,
        POST_,
        DELETE_
    };
};

struct ParseStatus {
    enum type {
        HEADER_INCOMPLETED,
        HEADER_COMPLETED,
        HEADER_FAILED,
        BODY_INCOMPLETED,
        BODY_COMPLETED,
        BODY_FAILED,
    };
};
