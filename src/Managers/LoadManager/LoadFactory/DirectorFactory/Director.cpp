#include "Director.hpp"
#include "ReaderSolution.hpp"
#include "BuilderSolution.hpp"
#include <stdexcept>

std::shared_ptr<BaseObject> Director::build(const std::string &filename, const std::string &builderType)
{
    auto readerCreator = ReaderSolution::getCreator(filename);
    if (!readerCreator)
        throw std::invalid_argument("Поддерживаются файлы OBJ и TXT.");

    auto reader = readerCreator->createReader();
    if (!reader)
        throw std::logic_error("Не удалось создать обработчик файла.");

    auto builder = BuilderSolution::create(builderType);
    if (!builder)
        throw std::invalid_argument("Неизвестное представление каркаса.");

    reader->open(filename);

    auto vertices = reader->readVertices();
    if (vertices.empty())
        throw std::invalid_argument("Файл не содержит вершин.");
    if (builderType == "matrix" && vertices.size() > 4096)
        throw std::invalid_argument("Для матрицы смежности допускается до 4096 вершин.");
    auto edges = reader->readEdges();
    if (edges.empty())
        throw std::invalid_argument("Файл не содержит рёбер.");

    for (auto &v : vertices)
        builder->buildVertex(v);

    for (auto &e : edges)
        builder->buildEdge(e.getStart(), e.getEnd());

    reader->close();

    return builder->getResult();
}