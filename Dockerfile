# Multi-stage build for BookReplay C++20 Server + Web Terminal (Railway-ready)
FROM gcc:13 AS builder
WORKDIR /app
COPY include/ include/
COPY src/PrototypeEngine.cpp src/PrototypeEngine.cpp
COPY server/bookreplay_server.cpp server/bookreplay_server.cpp
RUN g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic \
    -static-libstdc++ -static-libgcc \
    server/bookreplay_server.cpp src/PrototypeEngine.cpp \
    -I include -o bookreplay_server

FROM debian:bookworm-slim
RUN groupadd --system appuser && useradd --system --gid appuser --no-create-home appuser
WORKDIR /app
COPY --from=builder --chown=appuser:appuser /app/bookreplay_server ./bookreplay_server
COPY --chown=appuser:appuser frontend/ ./frontend/
USER appuser
ENV BOOKREPLAY_MODE=prod
ENV PORT=8080
ENV FRONTEND_DIR=/app/frontend
EXPOSE 8080
CMD ["./bookreplay_server"]
