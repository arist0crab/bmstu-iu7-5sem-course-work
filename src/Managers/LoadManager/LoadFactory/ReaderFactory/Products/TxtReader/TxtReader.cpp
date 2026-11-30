#include "TxtReader.hpp"
#include "TxtReaderException.hpp"
#include <filesystem>
#include <cmath>


void TxtReader::open(const std::string &filename)
{
    close();
    m_file.clear();
    m_file.open(std::filesystem::path(std::u8string(filename.begin(), filename.end())));
    if (!m_file.is_open())
        throw TxtReaderFileNotFoundException();
}

void TxtReader::close()
{
    if (m_file.is_open())
        m_file.close();
}

std::vector<Vertex> TxtReader::readVertices()
{
    std::vector<Vertex> vertices;
    std::string line;
    long long count = 0;
    
    if (!(m_file >> count) || count < 0 || count > 1000000)
        throw TxtReaderParseException("Failed to read vertices count");

    std::getline(m_file, line);
    
    for (long long i = 0; i < count; ++i)
    {
        double x, y, z;
        if (!(m_file >> x >> y >> z) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
            throw TxtReaderParseException("Failed to parse vertex");
        
        vertices.emplace_back(x, y, z);
    }
    
    return vertices;
}

std::vector<Edge> TxtReader::readEdges()
{
    std::vector<Edge> edges;
    std::string line;
    long long count = 0;
    
    if (!(m_file >> count) || count < 0 || count > 1000000)
        throw TxtReaderParseException("Failed to read edges count");

    std::getline(m_file, line);
    
    for (long long i = 0; i < count; ++i)
    {
        size_t start, end;
        if (!(m_file >> start >> end))
            throw TxtReaderParseException("Failed to parse edge");

        edges.emplace_back(start, end);
    }
    
    return edges;
}