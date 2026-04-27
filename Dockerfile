#build stage
FROM ubuntu:22.04 AS builder

#install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    libboost-all-dev \
    libasio-dev \
    wget \
    git \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .


#build the application
RUN mkdir build && cd build && cmake .. && make

#runner stage
FROM ubuntu:22.04

#install runtime dependencies
RUN apt-get update && apt-get install -y \
    libboost-system1.74.0 \
    libboost-thread1.74.0 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /app/build/ShoppingApp .
COPY --from=builder /app/templates ./templates
COPY --from=builder /app/static ./static

#ensure cart.txt exists
RUN touch cart.txt && chmod 666 cart.txt

EXPOSE 27000

CMD ["./ShoppingApp"]
