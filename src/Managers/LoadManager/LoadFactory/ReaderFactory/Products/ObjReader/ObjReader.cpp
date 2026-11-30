#include "ObjReader.hpp"
#include "ObjReaderException.hpp"
#include <filesystem>
#include <cmath>
#include <charconv>


void ObjReader::open(const std::string &filename)
{
    close();
    m_file.clear();
    m_file.open(std::filesystem::path(std::u8string(filename.begin(), filename.end())));
    if (!m_file.is_open())
        throw ObjReaderFileNotFoundException();
}

void ObjReader::close()
{
    if (m_file.is_open())
        m_file.close();
}

std::vector<Vertex> ObjReader::readVertices()
{
    std::vector<Vertex> vertices;
    std::string line;
    
    while (std::getline(m_file, line))
    {
        std::istringstream iss(line);
        std::string type;
        if (!(iss >> type) || type != "v")
            continue;
        double x, y, z;
        
        if (!(iss >> x >> y >> z) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
            throw ObjReaderParseException("Failed to parse vertex");
        
        vertices.emplace_back(x, y, z);
    }
    
    return vertices;
}

std::vector<Edge> ObjReader::readEdges()
{
    std::vector<Edge> edges;
    std::string line;
    
    m_file.clear();
    m_file.seekg(0);
    
    long long verticesSeen = 0;
    while (std::getline(m_file, line))
    {
        std::istringstream row(line);
        std::string type;
        if (!(row >> type))
            continue;
        if (type == "v")
        {
            ++verticesSeen;
            continue;
        }
        if (type != "f" && type != "l")
            continue;

        std::vector<size_t> indices;
        std::string part;
        while (row >> part && part.front() != '#')
        {
            const auto token = part.substr(0, part.find('/'));
            long long id = 0;
            const auto *end = token.data() + token.size();
            const auto [cursor, error] = std::from_chars(token.data(), end, id);
            if (error != std::errc() || cursor != end || id == 0 || id < -verticesSeen)
                throw ObjReaderParseException("Некорректный индекс OBJ.");
            indices.push_back(static_cast<size_t>(id > 0 ? id - 1 : verticesSeen + id));
        }
        if (indices.size() < (type == "f" ? 3u : 2u))
            throw ObjReaderParseException("Недостаточно вершин в записи OBJ.");
        for (size_t i = 1; i < indices.size(); ++i)
            edges.emplace_back(indices[i - 1], indices[i]);
        if (type == "f")
            edges.emplace_back(indices.back(), indices.front());
    }
    return edges;
}