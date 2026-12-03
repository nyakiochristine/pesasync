# Build a self-contained Spring Boot JAR.
FROM maven:3.9.9-eclipse-temurin-21 AS build
WORKDIR /workspace

COPY pom.xml .
RUN mvn -q -DskipTests dependency:go-offline

COPY src ./src
RUN mvn -q -DskipTests package

# Run only the JRE and the packaged application.
FROM eclipse-temurin:21-jre
WORKDIR /app

RUN mkdir -p /app/data
COPY --from=build /workspace/target/pesasync-server-0.1.0.jar /app/pesasync-server.jar

EXPOSE 8080
ENTRYPOINT ["java", "-jar", "/app/pesasync-server.jar"]
